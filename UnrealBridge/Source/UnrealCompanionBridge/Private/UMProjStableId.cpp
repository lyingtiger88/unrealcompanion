#include "UMProjStableId.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"

const FName FUMProjStableId::ActorIdTagPrefix(TEXT("UC.ActorId"));

bool FUMProjStableId::GetOrCreateActorId(
    AActor* Actor,
    FString& OutActorId,
    FString& OutError)
{
    OutActorId.Reset();
    OutError.Reset();

    if (Actor == nullptr)
    {
        OutError = TEXT("Cannot assign a stable ID to a null Actor.");
        return false;
    }

    for (const FName& Tag : Actor->Tags)
    {
        const FString TagString = Tag.ToString();
        const FString Prefix = TEXT("UC.ActorId:");
        if (TagString.StartsWith(Prefix, ESearchCase::CaseSensitive))
        {
            const FString Candidate = TagString.RightChop(Prefix.Len());
            FGuid Parsed;
            if (FGuid::Parse(Candidate, Parsed))
            {
                OutActorId = Parsed.ToString(EGuidFormats::DigitsWithHyphens).ToLower();

                UWorld* World = Actor->GetWorld();
                int32 Matches = 0;
                if (World != nullptr)
                {
                    const FName ExistingTag(*FString::Printf(
                        TEXT("UC.ActorId:%s"), *OutActorId));
                    for (TActorIterator<AActor> It(World); It; ++It)
                    {
                        if (It->Tags.Contains(ExistingTag))
                        {
                            ++Matches;
                        }
                    }
                }

                if (Matches > 1)
                {
                    OutError = FString::Printf(
                        TEXT("Stable Actor ID %s is duplicated in the current world."),
                        *OutActorId);
                    OutActorId.Reset();
                    return false;
                }

                return true;
            }

            OutError = TEXT("Actor contains a malformed UC.ActorId tag. It was not overwritten.");
            return false;
        }
    }

    const FGuid NewId = FGuid::NewGuid();
    OutActorId = NewId.ToString(EGuidFormats::DigitsWithHyphens).ToLower();

    Actor->Modify();
    Actor->Tags.Add(FName(*FString::Printf(TEXT("UC.ActorId:%s"), *OutActorId)));
    Actor->MarkPackageDirty();
    return true;
}

AActor* FUMProjStableId::FindActorById(UWorld* World, const FString& ActorId)
{
    if (World == nullptr || ActorId.IsEmpty())
    {
        return nullptr;
    }

    const FName RequiredTag(*FString::Printf(TEXT("UC.ActorId:%s"), *ActorId));
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        if (It->Tags.Contains(RequiredTag))
        {
            return *It;
        }
    }
    return nullptr;
}
