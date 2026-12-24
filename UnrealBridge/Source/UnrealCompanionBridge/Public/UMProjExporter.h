#pragma once

#include "CoreMinimal.h"

class FUMProjExporter
{
public:
    // Exports selected Actors as a directory-backed baseline package.
    // Existing package manifests are never overwritten.
    static bool ExportSelectedActors(
        const FString& OutputDirectory,
        int32& OutActorCount,
        FString& OutError);
};
