#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;

class FUMProjStableId
{
public:
    static const FName ActorIdTagPrefix;

    // Returns the existing ID or creates and persists a new ID tag on the Actor.
    static bool GetOrCreateActorId(AActor* Actor, FString& OutActorId, FString& OutError);

    // Resolves an Actor by its stable ID in the supplied world.
    static AActor* FindActorById(UWorld* World, const FString& ActorId);
};
