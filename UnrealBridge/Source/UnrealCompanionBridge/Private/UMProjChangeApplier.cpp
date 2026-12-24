#include "UMProjChangeApplier.h"

#include "Dom/JsonObject.h"
#include "Editor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "ScopedTransaction.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace UMProjChangeApplier
{
    static void AddIssue(
        FUMProjChangePreview& Preview,
        const TCHAR* Code,
        const FString& Message,
        const FString& OperationId)
    {
        FUMProjValidationIssue Issue;
        Issue.Severity = EUMProjValidationSeverity::Error;
        Issue.Code = Code;
        Issue.Message = Message;
        Issue.OperationId = OperationId;
        Preview.Issues.Add(MoveTemp(Issue));
    }

    static bool ReadVector(
        const TSharedPtr<FJsonObject>& Object,
        const TCHAR* Field,
        FVector& OutVector)
    {
        const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
        if (!Object.IsValid() || !Object->TryGetArrayField(Field, Values) ||
            Values == nullptr || Values->Num() != 3)
        {
            return false;
        }

        double Components[3] = {};
        for (int32 Index = 0; Index < 3; ++Index)
        {
            if (!(*Values)[Index].IsValid() ||
                !(*Values)[Index]->TryGetNumber(Components[Index]) ||
                !FMath::IsFinite(Components[Index]))
            {
                return false;
            }
        }

        OutVector = FVector(Components[0], Components[1], Components[2]);
        return true;
    }

    static bool ReadQuaternion(
        const TSharedPtr<FJsonObject>& Object,
        FQuat& OutRotation)
    {
        const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
        if (!Object.IsValid() || !Object->TryGetArrayField(TEXT("rotation"), Values) ||
            Values == nullptr || Values->Num() != 4)
        {
            return false;
        }

        double Components[4] = {};
        for (int32 Index = 0; Index < 4; ++Index)
        {
            if (!(*Values)[Index].IsValid() ||
                !(*Values)[Index]->TryGetNumber(Components[Index]) ||
                !FMath::IsFinite(Components[Index]))
            {
                return false;
            }
        }

        OutRotation = FQuat(
            Components[0], Components[1], Components[2], Components[3]);

        if (OutRotation.IsNearlyZero())
        {
            return false;
        }

        OutRotation.Normalize();
        return true;
    }

    static bool IsPathInsideRoot(
        const FString& RootDirectory,
        const FString& RelativePath,
        FString& OutAbsolutePath)
    {
        if (RelativePath.IsEmpty() || RelativePath.StartsWith(TEXT("/")) ||
            RelativePath.Contains(TEXT("\\")) || RelativePath.Contains(TEXT(":")))
        {
            return false;
        }

        TArray<FString> Segments;
        RelativePath.ParseIntoArray(Segments, TEXT("/"), true);
        for (const FString& Segment : Segments)
        {
            if (Segment == TEXT("..") || Segment == TEXT("."))
            {
                return false;
            }
        }

        const FString CanonicalRoot =
            FPaths::ConvertRelativePathToFull(RootDirectory) / TEXT("");
        OutAbsolutePath =
            FPaths::ConvertRelativePathToFull(CanonicalRoot / RelativePath);

        return OutAbsolutePath.StartsWith(
            CanonicalRoot, ESearchCase::CaseSensitive);
    }

    static AActor* FindActorByStableId(UWorld* World, const FString& ActorId)
    {
        if (World == nullptr)
        {
            return nullptr;
        }

        const FName RequiredTag(*FUMProjChangeApplier::MakeActorIdTag(ActorId));
        AActor* Match = nullptr;
        for (TActorIterator<AActor> It(World); It; ++It)
        {
            if (It->Tags.Contains(RequiredTag))
            {
                if (Match != nullptr)
                {
                    return nullptr; // Duplicate IDs are ambiguous and must never be guessed.
                }
                Match = *It;
            }
        }
        return Match;
    }

    static FString TransformStateString(const AActor* Actor)
    {
        const FTransform Transform = Actor->GetActorTransform();
        const FVector Location = Transform.GetLocation();
        const FQuat Rotation = Transform.GetRotation();
        const FVector Scale = Transform.GetScale3D();

        return FString::Printf(
            TEXT("L:%.9f,%.9f,%.9f|Q:%.9f,%.9f,%.9f,%.9f|S:%.9f,%.9f,%.9f"),
            Location.X, Location.Y, Location.Z,
            Rotation.X, Rotation.Y, Rotation.Z, Rotation.W,
            Scale.X, Scale.Y, Scale.Z);
    }

    static FString HashTransformState(const AActor* Actor)
    {
        FTCHARToUTF8 Utf8(*TransformStateString(Actor));
        uint8 Digest[FSHA1::DigestSize];
        FSHA1::HashBuffer(Utf8.Get(), Utf8.Length(), Digest);

        FString Hex;
        Hex.Reserve(FSHA1::DigestSize * 2);
        for (uint8 Byte : Digest)
        {
            Hex += FString::Printf(TEXT("%02x"), Byte);
        }
        return Hex;
    }
}

FString FUMProjChangeApplier::MakeActorIdTag(const FString& ActorId)
{
    return FString::Printf(TEXT("UC.ActorId:%s"), *ActorId);
}

FUMProjChangePreview FUMProjChangeApplier::PreviewDirectoryPackage(
    const FString& PackageRoot,
    const FUMProjManifest& Manifest)
{
    FUMProjChangePreview Preview;
    UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;

    if (World == nullptr)
    {
        UMProjChangeApplier::AddIssue(
            Preview, TEXT("editor.no_world"),
            TEXT("No active Unreal Editor world is available."), FString());
        return Preview;
    }

    for (const FUMProjOperationDescriptor& Descriptor : Manifest.Operations)
    {
        if (Descriptor.Kind != TEXT("actor.transform.set"))
        {
            UMProjChangeApplier::AddIssue(
                Preview, TEXT("operation.unsupported"),
                FString::Printf(TEXT("Unsupported operation kind: %s"),
                    *Descriptor.Kind), Descriptor.Id);
            continue;
        }

        FString PayloadPath;
        if (!UMProjChangeApplier::IsPathInsideRoot(
                PackageRoot, Descriptor.PayloadPath, PayloadPath))
        {
            UMProjChangeApplier::AddIssue(
                Preview, TEXT("payload.unsafe_path"),
                TEXT("Payload path escapes the package directory."),
                Descriptor.Id);
            continue;
        }

        FString PayloadText;
        if (!FFileHelper::LoadFileToString(PayloadText, *PayloadPath) ||
            PayloadText.IsEmpty() || PayloadText.Len() > 64 * 1024)
        {
            UMProjChangeApplier::AddIssue(
                Preview, TEXT("payload.unreadable"),
                TEXT("Payload is missing, empty, or exceeds the 64 KiB limit."),
                Descriptor.Id);
            continue;
        }

        TSharedPtr<FJsonObject> Payload;
        const TSharedRef<TJsonReader<>> Reader =
            TJsonReaderFactory<>::Create(PayloadText);
        if (!FJsonSerializer::Deserialize(Reader, Payload) || !Payload.IsValid())
        {
            UMProjChangeApplier::AddIssue(
                Preview, TEXT("payload.invalid_json"),
                TEXT("Operation payload is not valid JSON."), Descriptor.Id);
            continue;
        }

        FUMProjTransformChange Change;
        Change.OperationId = Descriptor.Id;
        Change.TargetId = Descriptor.TargetId;
        Change.ExpectedStateHash = Descriptor.ExpectedStateHash;

        if (!UMProjChangeApplier::ReadVector(
                Payload, TEXT("location"), Change.Location) ||
            !UMProjChangeApplier::ReadQuaternion(Payload, Change.Rotation) ||
            !UMProjChangeApplier::ReadVector(
                Payload, TEXT("scale"), Change.Scale))
        {
            UMProjChangeApplier::AddIssue(
                Preview, TEXT("payload.invalid_transform"),
                TEXT("Transform payload must contain finite location[3], rotation[4] and scale[3] arrays."),
                Descriptor.Id);
            continue;
        }

        AActor* Actor = UMProjChangeApplier::FindActorByStableId(
            World, Descriptor.TargetId);
        if (Actor == nullptr)
        {
            UMProjChangeApplier::AddIssue(
                Preview, TEXT("target.actor_not_found"),
                TEXT("No unique Actor with the requested stable ID was found. The ID may be missing or duplicated."),
                Descriptor.Id);
            continue;
        }

        const FString CurrentHash =
            UMProjChangeApplier::HashTransformState(Actor);
        if (!CurrentHash.Equals(
                Descriptor.ExpectedStateHash, ESearchCase::IgnoreCase))
        {
            UMProjChangeApplier::AddIssue(
                Preview, TEXT("operation.state_conflict"),
                TEXT("Actor transform differs from the package's expected source state."),
                Descriptor.Id);
            continue;
        }

        Change.ResolvedActor = Actor;
        Preview.TransformChanges.Add(MoveTemp(Change));
    }

    Preview.bCanApply =
        Preview.Issues.IsEmpty() &&
        Preview.TransformChanges.Num() == Manifest.Operations.Num();

    return Preview;
}

bool FUMProjChangeApplier::ApplyConfirmed(
    const FUMProjChangePreview& Preview,
    bool bUserConfirmed,
    FString& OutError)
{
    OutError.Reset();

    if (!bUserConfirmed)
    {
        OutError = TEXT("Apply was blocked because explicit user confirmation was not supplied.");
        return false;
    }

    if (!Preview.bCanApply || !Preview.Issues.IsEmpty() ||
        Preview.TransformChanges.IsEmpty())
    {
        OutError = TEXT("Preview is not valid or contains no applicable operations.");
        return false;
    }

    // Re-check all target references before changing any Actor.
    for (const FUMProjTransformChange& Change : Preview.TransformChanges)
    {
        AActor* Actor = Change.ResolvedActor.Get();
        if (Actor == nullptr ||
            !UMProjChangeApplier::HashTransformState(Actor).Equals(
                Change.ExpectedStateHash, ESearchCase::IgnoreCase))
        {
            OutError = FString::Printf(
                TEXT("Target for operation %s changed after preview. Run preview again."),
                *Change.OperationId);
            return false;
        }
    }

    const FScopedTransaction Transaction(
        NSLOCTEXT("UnrealCompanion", "ApplyUMProjChanges",
            "Apply Unreal Companion Changes"));

    for (const FUMProjTransformChange& Change : Preview.TransformChanges)
    {
        AActor* Actor = Change.ResolvedActor.Get();
        Actor->Modify();
        Actor->SetActorLocation(Change.Location, false, nullptr,
            ETeleportType::TeleportPhysics);
        Actor->SetActorRotation(Change.Rotation, ETeleportType::TeleportPhysics);
        Actor->SetActorScale3D(Change.Scale);
    }

    return true;
}
