#include "UMProjExporter.h"

#include "UMProjStableId.h"

#include "Editor.h"
#include "Engine/Selection.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"

namespace UMProjExporter
{
    static FString HashTransform(const AActor* Actor)
    {
        const FTransform T = Actor->GetActorTransform();
        const FVector L = T.GetLocation();
        const FQuat Q = T.GetRotation();
        const FVector S = T.GetScale3D();

        const FString Canonical = FString::Printf(
            TEXT("L:%.9f,%.9f,%.9f|Q:%.9f,%.9f,%.9f,%.9f|S:%.9f,%.9f,%.9f"),
            L.X, L.Y, L.Z, Q.X, Q.Y, Q.Z, Q.W, S.X, S.Y, S.Z);

        FTCHARToUTF8 Utf8(*Canonical);
        uint8 Digest[FSHA1::DigestSize];
        FSHA1::HashBuffer(Utf8.Get(), Utf8.Length(), Digest);

        FString Hex;
        for (uint8 Byte : Digest)
        {
            Hex += FString::Printf(TEXT("%02x"), Byte);
        }
        return Hex;
    }

    static TArray<TSharedPtr<FJsonValue>> VectorValues(const FVector& V)
    {
        TArray<TSharedPtr<FJsonValue>> Values;
        Values.Add(MakeShared<FJsonValueNumber>(V.X));
        Values.Add(MakeShared<FJsonValueNumber>(V.Y));
        Values.Add(MakeShared<FJsonValueNumber>(V.Z));
        return Values;
    }
}

bool FUMProjExporter::ExportSelectedActors(
    const FString& OutputDirectory,
    int32& OutActorCount,
    FString& OutError)
{
    OutActorCount = 0;
    OutError.Reset();

    if (GEditor == nullptr)
    {
        OutError = TEXT("Unreal Editor is not available.");
        return false;
    }

    const FString Root = FPaths::ConvertRelativePathToFull(OutputDirectory);
    if (Root.IsEmpty())
    {
        OutError = TEXT("Output directory is empty.");
        return false;
    }

    const FString ManifestPath = FPaths::Combine(Root, TEXT("manifest.json"));
    if (IFileManager::Get().FileExists(*ManifestPath))
    {
        OutError = TEXT("The selected directory already contains manifest.json. Export was stopped to avoid overwriting it.");
        return false;
    }

    TArray<AActor*> SelectedActors;
    for (FSelectionIterator It(GEditor->GetSelectedActors()); It; ++It)
    {
        if (AActor* Actor = Cast<AActor>(*It))
        {
            SelectedActors.Add(Actor);
        }
    }

    if (SelectedActors.IsEmpty())
    {
        OutError = TEXT("Select at least one Actor in the Level before exporting.");
        return false;
    }

    const FString OperationsDirectory =
        FPaths::Combine(Root, TEXT("operations"));

    if (!IFileManager::Get().MakeDirectory(*OperationsDirectory, true))
    {
        OutError = TEXT("Could not create the package operations directory.");
        return false;
    }

    FString ProjectId;
    const FString IdentityDirectory =
        FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("UnrealCompanion"));
    const FString IdentityPath =
        FPaths::Combine(IdentityDirectory, TEXT("ProjectId.txt"));

    IFileManager::Get().MakeDirectory(*IdentityDirectory, true);
    FFileHelper::LoadFileToString(ProjectId, *IdentityPath);

    FGuid ParsedProjectId;
    if (!FGuid::Parse(ProjectId.TrimStartAndEnd(), ParsedProjectId))
    {
        ProjectId = FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphens).ToLower();
        if (!FFileHelper::SaveStringToFile(ProjectId, *IdentityPath))
        {
            OutError = TEXT("Could not persist the Unreal Companion project identity.");
            return false;
        }
    }

    TSharedRef<FJsonObject> Manifest = MakeShared<FJsonObject>();
    Manifest->SetStringField(TEXT("format"), TEXT("unreal-companion"));
    Manifest->SetStringField(TEXT("formatVersion"), TEXT("0.1.0"));
    Manifest->SetStringField(TEXT("packageId"),
        FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphens).ToLower());
    Manifest->SetStringField(TEXT("createdAtUtc"),
        FDateTime::UtcNow().ToIso8601());

    TSharedRef<FJsonObject> Source = MakeShared<FJsonObject>();
    Source->SetStringField(TEXT("projectId"), ProjectId);
    Source->SetStringField(TEXT("projectName"), FApp::GetProjectName());
    Source->SetStringField(TEXT("engineVersion"), FEngineVersion::Current().ToString());
    Manifest->SetObjectField(TEXT("source"), Source);

    TArray<TSharedPtr<FJsonValue>> OperationValues;

    for (AActor* Actor : SelectedActors)
    {
        FString ActorId;
        if (!FUMProjStableId::GetOrCreateActorId(Actor, ActorId, OutError))
        {
            return false;
        }

        const FString OperationId =
            FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphens).ToLower();
        const FString RelativePayloadPath =
            FString::Printf(TEXT("operations/%s.json"), *OperationId);
        const FString AbsolutePayloadPath =
            FPaths::Combine(Root, RelativePayloadPath);

        const FTransform Transform = Actor->GetActorTransform();
        TSharedRef<FJsonObject> Payload = MakeShared<FJsonObject>();
        Payload->SetArrayField(TEXT("location"),
            UMProjExporter::VectorValues(Transform.GetLocation()));
        TArray<TSharedPtr<FJsonValue>> RotationValues;
        RotationValues.Add(MakeShared<FJsonValueNumber>(Transform.GetRotation().X));
        RotationValues.Add(MakeShared<FJsonValueNumber>(Transform.GetRotation().Y));
        RotationValues.Add(MakeShared<FJsonValueNumber>(Transform.GetRotation().Z));
        RotationValues.Add(MakeShared<FJsonValueNumber>(Transform.GetRotation().W));
        Payload->SetArrayField(TEXT("rotation"), RotationValues);
        Payload->SetArrayField(TEXT("scale"),
            UMProjExporter::VectorValues(Transform.GetScale3D()));

        FString PayloadText;
        const TSharedRef<TJsonWriter<>> PayloadWriter =
            TJsonWriterFactory<>::Create(&PayloadText);
        if (!FJsonSerializer::Serialize(Payload, PayloadWriter) ||
            !FFileHelper::SaveStringToFile(PayloadText, *AbsolutePayloadPath))
        {
            OutError = FString::Printf(
                TEXT("Failed to write payload for Actor %s."), *Actor->GetName());
            return false;
        }

        TSharedRef<FJsonObject> Operation = MakeShared<FJsonObject>();
        Operation->SetStringField(TEXT("id"), OperationId);
        Operation->SetStringField(TEXT("kind"), TEXT("actor.transform.set"));
        Operation->SetStringField(TEXT("targetId"), ActorId);
        Operation->SetStringField(TEXT("payloadPath"), RelativePayloadPath);
        Operation->SetStringField(TEXT("expectedStateHash"),
            UMProjExporter::HashTransform(Actor));
        OperationValues.Add(MakeShared<FJsonValueObject>(Operation));
        ++OutActorCount;
    }

    Manifest->SetArrayField(TEXT("operations"), OperationValues);

    FString ManifestText;
    const TSharedRef<TJsonWriter<>> ManifestWriter =
        TJsonWriterFactory<>::Create(&ManifestText);

    if (!FJsonSerializer::Serialize(Manifest, ManifestWriter) ||
        !FFileHelper::SaveStringToFile(ManifestText, *ManifestPath))
    {
        OutError = TEXT("Failed to write package manifest.");
        return false;
    }

    return true;
}
