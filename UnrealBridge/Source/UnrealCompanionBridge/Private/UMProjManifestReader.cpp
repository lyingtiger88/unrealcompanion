#include "UMProjManifestReader.h"

#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace UMProjManifestReader
{
    static bool ReadRequiredString(
        const TSharedPtr<FJsonObject>& Object,
        const TCHAR* Field,
        FString& OutValue,
        FString& OutError)
    {
        if (!Object.IsValid() || !Object->TryGetStringField(Field, OutValue) ||
            OutValue.IsEmpty())
        {
            OutError = FString::Printf(
                TEXT("Required string field '%s' is missing or empty."), Field);
            return false;
        }
        return true;
    }

    static bool ReadOptionalString(
        const TSharedPtr<FJsonObject>& Object,
        const TCHAR* Field,
        FString& OutValue)
    {
        if (!Object.IsValid())
        {
            return false;
        }
        return Object->TryGetStringField(Field, OutValue);
    }
}

bool FUMProjManifestReader::LoadFromFile(
    const FString& ManifestFilePath,
    FUMProjManifest& OutManifest,
    FString& OutError)
{
    OutError.Reset();
    OutManifest = FUMProjManifest();

    const FString AbsolutePath = FPaths::ConvertRelativePathToFull(ManifestFilePath);
    const int64 FileSize = IFileManager::Get().FileSize(*AbsolutePath);

    if (FileSize < 0)
    {
        OutError = TEXT("Manifest file does not exist or cannot be accessed.");
        return false;
    }

    if (FileSize == 0 || FileSize > MaxManifestBytes)
    {
        OutError = TEXT("Manifest file is empty or exceeds the 2 MiB limit.");
        return false;
    }

    FString JsonText;
    if (!FFileHelper::LoadFileToString(JsonText, *AbsolutePath))
    {
        OutError = TEXT("Failed to read manifest file.");
        return false;
    }

    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
    {
        OutError = TEXT("Manifest is not valid JSON.");
        return false;
    }

    if (!UMProjManifestReader::ReadRequiredString(
            Root, TEXT("format"), OutManifest.Format, OutError) ||
        !UMProjManifestReader::ReadRequiredString(
            Root, TEXT("formatVersion"), OutManifest.FormatVersion, OutError) ||
        !UMProjManifestReader::ReadRequiredString(
            Root, TEXT("packageId"), OutManifest.PackageId, OutError) ||
        !UMProjManifestReader::ReadRequiredString(
            Root, TEXT("createdAtUtc"), OutManifest.CreatedAtUtc, OutError))
    {
        return false;
    }

    const TSharedPtr<FJsonObject>* SourceObject = nullptr;
    if (!Root->TryGetObjectField(TEXT("source"), SourceObject) ||
        SourceObject == nullptr || !SourceObject->IsValid())
    {
        OutError = TEXT("Required object field 'source' is missing.");
        return false;
    }

    if (!UMProjManifestReader::ReadRequiredString(
            *SourceObject, TEXT("projectId"),
            OutManifest.Source.ProjectId, OutError) ||
        !UMProjManifestReader::ReadRequiredString(
            *SourceObject, TEXT("projectName"),
            OutManifest.Source.ProjectName, OutError) ||
        !UMProjManifestReader::ReadRequiredString(
            *SourceObject, TEXT("engineVersion"),
            OutManifest.Source.EngineVersion, OutError))
    {
        return false;
    }

    const TArray<TSharedPtr<FJsonValue>>* Operations = nullptr;
    if (!Root->TryGetArrayField(TEXT("operations"), Operations) ||
        Operations == nullptr)
    {
        OutError = TEXT("Required array field 'operations' is missing.");
        return false;
    }

    if (Operations->Num() > 100000)
    {
        OutError = TEXT("Operation count exceeds the 100000 entry limit.");
        return false;
    }

    OutManifest.Operations.Reserve(Operations->Num());
    for (int32 Index = 0; Index < Operations->Num(); ++Index)
    {
        const TSharedPtr<FJsonObject> OperationObject =
            (*Operations)[Index].IsValid()
                ? (*Operations)[Index]->AsObject()
                : nullptr;

        if (!OperationObject.IsValid())
        {
            OutError = FString::Printf(
                TEXT("Operation at index %d is not a JSON object."), Index);
            OutManifest.Operations.Reset();
            return false;
        }

        FUMProjOperationDescriptor Operation;
        if (!UMProjManifestReader::ReadRequiredString(
                OperationObject, TEXT("id"), Operation.Id, OutError) ||
            !UMProjManifestReader::ReadRequiredString(
                OperationObject, TEXT("kind"), Operation.Kind, OutError) ||
            !UMProjManifestReader::ReadRequiredString(
                OperationObject, TEXT("targetId"), Operation.TargetId, OutError) ||
            !UMProjManifestReader::ReadRequiredString(
                OperationObject, TEXT("payloadPath"), Operation.PayloadPath, OutError) ||
            !UMProjManifestReader::ReadRequiredString(
                OperationObject, TEXT("expectedStateHash"),
                Operation.ExpectedStateHash, OutError))
        {
            OutManifest.Operations.Reset();
            return false;
        }

        OutManifest.Operations.Add(MoveTemp(Operation));
    }

    return true;
}
