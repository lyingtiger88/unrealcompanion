#include "UMProjValidator.h"

namespace UMProj
{
    static void AddError(
        FUMProjValidationReport& Report,
        const TCHAR* Code,
        const FString& Message,
        const FString& OperationId = FString())
    {
        FUMProjValidationIssue Issue;
        Issue.Severity = EUMProjValidationSeverity::Error;
        Issue.Code = Code;
        Issue.Message = Message;
        Issue.OperationId = OperationId;
        Report.Issues.Add(MoveTemp(Issue));
    }
}

bool FUMProjValidator::IsUuid(const FString& Value)
{
    // Canonical UUID text: 8-4-4-4-12 hexadecimal characters.
    if (Value.Len() != 36)
    {
        return false;
    }

    for (int32 Index = 0; Index < Value.Len(); ++Index)
    {
        const bool bHyphenPosition =
            Index == 8 || Index == 13 || Index == 18 || Index == 23;

        if (bHyphenPosition)
        {
            if (Value[Index] != TCHAR('-'))
            {
                return false;
            }
        }
        else if (!FChar::IsHexDigit(Value[Index]))
        {
            return false;
        }
    }

    return true;
}

bool FUMProjValidator::IsSafeRelativePath(const FString& Value)
{
    if (Value.IsEmpty() || Value.StartsWith(TEXT("/")) ||
        Value.Contains(TEXT("\\")) || Value.Contains(TEXT(":")))
    {
        return false;
    }

    TArray<FString> Segments;
    Value.ParseIntoArray(Segments, TEXT("/"), true);

    if (Segments.IsEmpty())
    {
        return false;
    }

    for (const FString& Segment : Segments)
    {
        if (Segment == TEXT("..") || Segment == TEXT("."))
        {
            return false;
        }
    }

    return true;
}

FUMProjValidationReport FUMProjValidator::ValidateManifest(
    const FUMProjManifest& Manifest,
    const FString& DestinationEngineVersion)
{
    FUMProjValidationReport Report;
    Report.bIsValid = false;

    if (Manifest.Format != TEXT("unreal-companion"))
    {
        UMProj::AddError(Report, TEXT("manifest.invalid_format"),
            TEXT("Unsupported or missing package format identifier."));
    }

    if (Manifest.FormatVersion != TEXT("0.1.0"))
    {
        UMProj::AddError(Report, TEXT("manifest.unsupported_version"),
            FString::Printf(TEXT("Unsupported UMProj format version: %s"),
                *Manifest.FormatVersion));
    }

    if (!IsUuid(Manifest.PackageId))
    {
        UMProj::AddError(Report, TEXT("manifest.invalid_package_id"),
            TEXT("PackageId must be a canonical UUID."));
    }

    if (!IsUuid(Manifest.Source.ProjectId))
    {
        UMProj::AddError(Report, TEXT("manifest.invalid_project_id"),
            TEXT("Source ProjectId must be a canonical UUID."));
    }

    if (Manifest.CreatedAtUtc.IsEmpty() ||
        !Manifest.CreatedAtUtc.EndsWith(TEXT("Z"), ESearchCase::IgnoreCase))
    {
        UMProj::AddError(Report, TEXT("manifest.invalid_created_at"),
            TEXT("CreatedAtUtc must be a non-empty UTC timestamp ending in Z."));
    }

    if (Manifest.Source.EngineVersion.IsEmpty())
    {
        UMProj::AddError(Report, TEXT("manifest.missing_engine_version"),
            TEXT("Source engine version is required."));
    }
    else if (!DestinationEngineVersion.IsEmpty() &&
             Manifest.Source.EngineVersion != DestinationEngineVersion)
    {
        UMProj::AddError(Report, TEXT("manifest.engine_version_mismatch"),
            FString::Printf(TEXT("Package engine version %s differs from destination %s."),
                *Manifest.Source.EngineVersion, *DestinationEngineVersion));
    }

    if (Manifest.Operations.Num() > MaxOperations)
    {
        UMProj::AddError(Report, TEXT("manifest.too_many_operations"),
            TEXT("Operation count exceeds the configured safety limit."));
    }

    TSet<FString> SeenOperationIds;
    for (const FUMProjOperationDescriptor& Operation : Manifest.Operations)
    {
        if (!IsUuid(Operation.Id))
        {
            UMProj::AddError(Report, TEXT("operation.invalid_id"),
                TEXT("Operation ID must be a canonical UUID."), Operation.Id);
        }

        if (SeenOperationIds.Contains(Operation.Id))
        {
            UMProj::AddError(Report, TEXT("operation.duplicate_id"),
                TEXT("Duplicate operation ID."), Operation.Id);
        }
        SeenOperationIds.Add(Operation.Id);

        if (Operation.Kind.IsEmpty() || Operation.TargetId.IsEmpty())
        {
            UMProj::AddError(Report, TEXT("operation.missing_identity"),
                TEXT("Operation kind and target ID are required."), Operation.Id);
        }

        if (!IsSafeRelativePath(Operation.PayloadPath))
        {
            UMProj::AddError(Report, TEXT("operation.unsafe_payload_path"),
                TEXT("Payload path must be a safe relative path."), Operation.Id);
        }

        bool bValidSha1 = Operation.ExpectedStateHash.Len() == 40;
        for (TCHAR Character : Operation.ExpectedStateHash)
        {
            bValidSha1 = bValidSha1 && FChar::IsHexDigit(Character);
        }
        if (!bValidSha1)
        {
            UMProj::AddError(Report, TEXT("operation.invalid_expected_hash"),
                TEXT("ExpectedStateHash must be a 40-character SHA-1 hex string."),
                Operation.Id);
        }
    }

    Report.bIsValid = Report.Issues.IsEmpty();
    return Report;
}
