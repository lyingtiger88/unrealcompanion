#include "UnrealCompanionBridge.h"

#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FUnrealCompanionBridgeModule, UnrealCompanionBridge)

void FUnrealCompanionBridgeModule::StartupModule()
{
    UE_LOG(LogTemp, Log, TEXT("Unreal Companion Bridge 0.1.0 loaded."));
}

void FUnrealCompanionBridgeModule::ShutdownModule()
{
    UE_LOG(LogTemp, Log, TEXT("Unreal Companion Bridge shutdown."));
}
