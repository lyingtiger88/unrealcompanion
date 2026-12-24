#include "UnrealCompanionBridge.h"
#include "SUnrealCompanionBridgePanel.h"

#include "Framework/Docking/TabManager.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "FUnrealCompanionBridgeModule"

namespace UnrealCompanionBridge
{
    static const FName BridgeTabName(TEXT("UnrealCompanionBridge"));
}

IMPLEMENT_MODULE(FUnrealCompanionBridgeModule, UnrealCompanionBridge)

void FUnrealCompanionBridgeModule::StartupModule()
{
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
        UnrealCompanionBridge::BridgeTabName,
        FOnSpawnTab::CreateLambda([](const FSpawnTabArgs&)
        {
            return SNew(SDockTab)
                .TabRole(ETabRole::NomadTab)
                [
                    SNew(SUnrealCompanionBridgePanel)
                ];
        }))
        .SetDisplayName(LOCTEXT("BridgeTabTitle", "Unreal Companion Bridge"))
        .SetTooltipText(LOCTEXT(
            "BridgeTabTooltip",
            "Validate and apply Unreal Companion change packages."));

    UToolMenus::RegisterStartupCallback(
        FSimpleMulticastDelegate::FDelegate::CreateRaw(
            this, &FUnrealCompanionBridgeModule::RegisterMenus));

    UE_LOG(LogTemp, Log, TEXT("Unreal Companion Bridge 0.1.0 loaded."));
}

void FUnrealCompanionBridgeModule::ShutdownModule()
{
    UToolMenus::UnRegisterStartupCallback(this);
    UToolMenus::UnregisterOwner(this);
    FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(
        UnrealCompanionBridge::BridgeTabName);

    UE_LOG(LogTemp, Log, TEXT("Unreal Companion Bridge shutdown."));
}

void FUnrealCompanionBridgeModule::RegisterMenus()
{
    FToolMenuOwnerScoped OwnerScoped(this);
    UToolMenu* Menu = UToolMenus::Get()->ExtendMenu(
        "LevelEditor.MainMenu.Window");

    FToolMenuSection& Section = Menu->FindOrAddSection("WindowLayout");
    Section.AddMenuEntry(
        "OpenUnrealCompanionBridge",
        LOCTEXT("OpenBridgeMenuLabel", "Unreal Companion Bridge"),
        LOCTEXT("OpenBridgeMenuTooltip", "Open the Unreal Companion package bridge."),
        FSlateIcon(),
        FUIAction(FExecuteAction::CreateLambda([]()
        {
            FGlobalTabmanager::Get()->TryInvokeTab(
                UnrealCompanionBridge::BridgeTabName);
        })));
}

#undef LOCTEXT_NAMESPACE
