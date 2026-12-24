#pragma once

#include "CoreMinimal.h"
#include "UMProjTypes.generated.h"

USTRUCT()
struct FUMProjSourceInfo
{
    GENERATED_BODY()

    UPROPERTY()
    FString ProjectId;

    UPROPERTY()
    FString ProjectName;

    UPROPERTY()
    FString EngineVersion;
};

USTRUCT()
struct FUMProjOperationDescriptor
{
    GENERATED_BODY()

    UPROPERTY()
    FString Id;

    UPROPERTY()
    FString Kind;

    UPROPERTY()
    FString TargetId;

    UPROPERTY()
    FString PayloadPath;

    UPROPERTY()
    FString ExpectedStateHash;
};

USTRUCT()
struct FUMProjManifest
{
    GENERATED_BODY()

    UPROPERTY()
    FString Format;

    UPROPERTY()
    FString FormatVersion;

    UPROPERTY()
    FString PackageId;

    UPROPERTY()
    FString CreatedAtUtc;

    UPROPERTY()
    FUMProjSourceInfo Source;

    UPROPERTY()
    TArray<FUMProjOperationDescriptor> Operations;
};

UENUM()
enum class EUMProjValidationSeverity : uint8
{
    Info,
    Warning,
    Error
};

USTRUCT()
struct FUMProjValidationIssue
{
    GENERATED_BODY()

    UPROPERTY()
    EUMProjValidationSeverity Severity = EUMProjValidationSeverity::Error;

    UPROPERTY()
    FString Code;

    UPROPERTY()
    FString Message;

    UPROPERTY()
    FString OperationId;
};

USTRUCT()
struct FUMProjValidationReport
{
    GENERATED_BODY()

    UPROPERTY()
    bool bIsValid = false;

    UPROPERTY()
    TArray<FUMProjValidationIssue> Issues;
};
