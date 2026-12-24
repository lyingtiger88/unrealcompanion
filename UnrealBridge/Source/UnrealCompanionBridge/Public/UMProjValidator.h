#pragma once

#include "CoreMinimal.h"
#include "UMProjTypes.h"

class FUMProjValidator
{
public:
    static constexpr int32 MaxManifestBytes = 2 * 1024 * 1024;
    static constexpr int32 MaxOperations = 100000;

    static FUMProjValidationReport ValidateManifest(
        const FUMProjManifest& Manifest,
        const FString& DestinationEngineVersion);

private:
    static bool IsUuid(const FString& Value);
    static bool IsSafeRelativePath(const FString& Value);
};
