#pragma once

#include "CoreMinimal.h"
#include "UMProjTypes.h"

class FUMProjManifestReader
{
public:
    static constexpr int64 MaxManifestBytes = 2ll * 1024ll * 1024ll;

    static bool LoadFromFile(
        const FString& ManifestFilePath,
        FUMProjManifest& OutManifest,
        FString& OutError);
};
