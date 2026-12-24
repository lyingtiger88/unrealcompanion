using UnrealBuildTool;

public class UnrealCompanionBridge : ModuleRules
{
    public UnrealCompanionBridge(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "CoreUObject",
                "Engine"
            });

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "UnrealEd",
                "Json",
                "JsonUtilities",
                "Projects",
                "Slate",
                "SlateCore",
                "DesktopPlatform",
                "ToolMenus"
            });
    }
}
