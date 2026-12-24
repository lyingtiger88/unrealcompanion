#pragma once

#include "CoreMinimal.h"
#include "UMProjTypes.h"

class AActor;

struct FUMProjTransformChange
{
    FString OperationId;
    FString TargetId;
    FString ExpectedStateHash;
    FVector Location = FVector::ZeroVector;
    FQuat Rotation = FQuat::Identity;
    FVector Scale = FVector::OneVector;
    TWeakObjectPtr<AActor> ResolvedActor;
};

struct FUMProjChangePreview
{
    bool bCanApply = false;
    TArray<FUMProjValidationIssue> Issues;
    TArray<FUMProjTransformChange> TransformChanges;
};

class FUMProjChangeApplier
{
public:
    // Preview is read-only. It never mutates the destination project.
    static FUMProjChangePreview PreviewDirectoryPackage(
        const FString& PackageRoot,
        const FUMProjManifest& Manifest);

    // Applying requires an explicit confirmation flag from the editor UI.
    static bool ApplyConfirmed(
        const FUMProjChangePreview& Preview,
        bool bUserConfirmed,
        FString& OutError);

    // Stable actor IDs are represented by Actor tags: UC.ActorId:<UUID>.
    static FString MakeActorIdTag(const FString& ActorId);
};
