#include "SUnrealCompanionBridgePanel.h"

#include "UMProjManifestReader.h"
#include "UMProjExporter.h"
#include "UMProjValidator.h"

#include "DesktopPlatformModule.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Misc/App.h"
#include "Misc/EngineVersion.h"
#include "Misc/Paths.h"
#include "Styling/AppStyle.h"
#include "Misc/MessageDialog.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Text/STextBlock.h"

void SUnrealCompanionBridgePanel::Construct(const FArguments& Arguments)
{
    ChildSlot
    [
        SNew(SBorder)
        .Padding(12.0f)
        [
            SNew(SVerticalBox)

            + SVerticalBox::Slot()
            .AutoHeight()
            .Padding(0, 0, 0, 8)
            [
                SNew(STextBlock)
                .Text(FText::FromString(TEXT("Unreal Companion Bridge")))
                .Font(FAppStyle::Get().GetFontStyle("Heading2"))
            ]

            + SVerticalBox::Slot()
            .AutoHeight()
            .Padding(0, 0, 0, 8)
            [
                SNew(STextBlock)
                .Text(FText::FromString(
                    TEXT("WARNING: The current Bridge directory workflow is LEGACY AND UNENCRYPTED. It is retained only for migration/testing and is not the new binary UCP format. Do not use it for confidential project data. Preview is read-only; applying requires confirmation.")))
                .AutoWrapText(true)
            ]

            + SVerticalBox::Slot()
            .AutoHeight()
            .Padding(0, 0, 0, 6)
            [
                SNew(SButton)
                .Text(FText::FromString(TEXT("Legacy Unencrypted Export (Migration Only)")))
                .OnClicked(this, &SUnrealCompanionBridgePanel::OnExportSelectedActors)
            ]

            + SVerticalBox::Slot()
            .AutoHeight()
            .Padding(0, 0, 0, 6)
            [
                SNew(SButton)
                .Text(FText::FromString(TEXT("Choose Legacy Unencrypted Package Folder")))
                .OnClicked(this, &SUnrealCompanionBridgePanel::OnChoosePackage)
            ]

            + SVerticalBox::Slot()
            .AutoHeight()
            .Padding(0, 0, 0, 6)
            [
                SNew(SButton)
                .Text(FText::FromString(TEXT("Validate and Preview")))
                .OnClicked(this, &SUnrealCompanionBridgePanel::OnPreviewPackage)
            ]

            + SVerticalBox::Slot()
            .AutoHeight()
            .Padding(0, 0, 0, 6)
            [
                SNew(SButton)
                .Text(FText::FromString(TEXT("Apply Previewed Changes")))
                .OnClicked(this, &SUnrealCompanionBridgePanel::OnApplyPackage)
            ]

            + SVerticalBox::Slot()
            .AutoHeight()
            .Padding(0, 8, 0, 0)
            [
                SNew(SSeparator)
            ]

            + SVerticalBox::Slot()
            .FillHeight(1.0f)
            [
                SNew(SScrollBox)
                + SScrollBox::Slot()
                [
                    SAssignNew(StatusText, STextBlock)
                    .Text(FText::FromString(TEXT("No package selected.")))
                    .AutoWrapText(true)
                ]
            ]
        ]
    ];
}

void SUnrealCompanionBridgePanel::SetStatus(const FString& NewStatus)
{
    if (StatusText.IsValid())
    {
        StatusText->SetText(FText::FromString(NewStatus));
    }
}

FReply SUnrealCompanionBridgePanel::OnExportSelectedActors()
{
    if (!FDesktopPlatformModule::Get())
    {
        SetStatus(TEXT("Desktop platform dialog service is unavailable."));
        return FReply::Handled();
    }

    void* ParentWindowHandle =
        FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr);

    FString OutputDirectory;
    const bool bSelected = FDesktopPlatformModule::Get()->OpenDirectoryDialog(
        ParentWindowHandle,
        TEXT("Choose an empty folder for the LEGACY UNENCRYPTED export"),
        FPaths::ProjectSavedDir(),
        OutputDirectory);

    if (!bSelected)
    {
        return FReply::Handled();
    }

    int32 ExportedActorCount = 0;
    FString Error;
    if (!FUMProjExporter::ExportSelectedActors(
            OutputDirectory, ExportedActorCount, Error))
    {
        SetStatus(FString::Printf(TEXT("Export failed:\n%s"), *Error));
        return FReply::Handled();
    }

    PackageRoot = OutputDirectory;
    Manifest = FUMProjManifest();
    Preview = FUMProjChangePreview();

    SetStatus(FString::Printf(
        TEXT("Exported %d selected Actor(s).\nPackage: %s\nThis is a baseline snapshot. Change an operation payload on the mobile side, then select this folder and run Validate and Preview."),
        ExportedActorCount, *OutputDirectory));
    return FReply::Handled();
}

FReply SUnrealCompanionBridgePanel::OnChoosePackage()
{
    if (!FDesktopPlatformModule::Get())
    {
        SetStatus(TEXT("Desktop platform dialog service is unavailable."));
        return FReply::Handled();
    }

    void* ParentWindowHandle =
        FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr);

    FString SelectedDirectory;
    const bool bSelected = FDesktopPlatformModule::Get()->OpenDirectoryDialog(
        ParentWindowHandle,
        TEXT("Select LEGACY UNENCRYPTED package directory"),
        FPaths::ProjectDir(),
        SelectedDirectory);

    if (bSelected)
    {
        PackageRoot = SelectedDirectory;
        Manifest = FUMProjManifest();
        Preview = FUMProjChangePreview();
        SetStatus(FString::Printf(
            TEXT("Selected package directory:\n%s\nRun Validate and Preview before applying."),
            *PackageRoot));
    }

    return FReply::Handled();
}

FReply SUnrealCompanionBridgePanel::OnPreviewPackage()
{
    if (PackageRoot.IsEmpty())
    {
        SetStatus(TEXT("Select a package directory first."));
        return FReply::Handled();
    }

    FString Error;
    const FString ManifestPath = FPaths::Combine(PackageRoot, TEXT("manifest.json"));
    if (!FUMProjManifestReader::LoadFromFile(ManifestPath, Manifest, Error))
    {
        Preview = FUMProjChangePreview();
        SetStatus(FString::Printf(TEXT("Manifest read failed:\n%s"), *Error));
        return FReply::Handled();
    }

    const FString EngineVersion = FEngineVersion::Current().ToString();
    const FUMProjValidationReport Validation =
        FUMProjValidator::ValidateManifest(Manifest, EngineVersion);

    if (!Validation.bIsValid)
    {
        FString ReportText = TEXT("Package validation failed:\n");
        for (const FUMProjValidationIssue& Issue : Validation.Issues)
        {
            ReportText += FString::Printf(
                TEXT("\n[%s] %s: %s"),
                *Issue.Code, *Issue.OperationId, *Issue.Message);
        }
        Preview = FUMProjChangePreview();
        SetStatus(ReportText);
        return FReply::Handled();
    }

    Preview = FUMProjChangeApplier::PreviewDirectoryPackage(PackageRoot, Manifest);

    FString ReportText = FString::Printf(
        TEXT("Preview result: %s\nOperations: %d\nApplicable transforms: %d"),
        Preview.bCanApply ? TEXT("READY") : TEXT("BLOCKED"),
        Manifest.Operations.Num(),
        Preview.TransformChanges.Num());

    for (const FUMProjValidationIssue& Issue : Preview.Issues)
    {
        ReportText += FString::Printf(
            TEXT("\n\n[%s] %s: %s"),
            *Issue.Code, *Issue.OperationId, *Issue.Message);
    }

    SetStatus(ReportText);
    return FReply::Handled();
}

FReply SUnrealCompanionBridgePanel::OnApplyPackage()
{
    if (!Preview.bCanApply)
    {
        SetStatus(TEXT("There is no valid preview to apply. Run validation and preview first."));
        return FReply::Handled();
    }

    const EAppReturnType::Type Confirmation = FMessageDialog::Open(
        EAppMsgType::YesNo,
        FText::FromString(FString::Printf(
            TEXT("Apply %d Actor transform operation(s) to the current Level?"),
            Preview.TransformChanges.Num())));

    if (Confirmation != EAppReturnType::Yes)
    {
        SetStatus(TEXT("Apply cancelled. No project changes were made."));
        return FReply::Handled();
    }

    FString Error;
    if (!FUMProjChangeApplier::ApplyConfirmed(Preview, true, Error))
    {
        SetStatus(FString::Printf(TEXT("Apply failed:\n%s"), *Error));
        return FReply::Handled();
    }

    Preview = FUMProjChangePreview();
    SetStatus(TEXT("Changes applied in an Unreal Editor transaction. Save the Level to persist them."));
    return FReply::Handled();
}
