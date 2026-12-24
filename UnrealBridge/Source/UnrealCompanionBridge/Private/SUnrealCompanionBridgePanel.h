#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "UMProjTypes.h"
#include "UMProjChangeApplier.h"

class STextBlock;

class SUnrealCompanionBridgePanel final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SUnrealCompanionBridgePanel) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& Arguments);

private:
    FReply OnExportSelectedActors();
    FReply OnChoosePackage();
    FReply OnPreviewPackage();
    FReply OnApplyPackage();

    void SetStatus(const FString& NewStatus);

    FString PackageRoot;
    FUMProjManifest Manifest;
    FUMProjChangePreview Preview;
    TSharedPtr<STextBlock> StatusText;
};
