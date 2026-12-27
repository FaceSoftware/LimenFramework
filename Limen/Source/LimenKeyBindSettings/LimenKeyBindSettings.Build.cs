using UnrealBuildTool;

public class LimenKeyBindSettings : ModuleRules
{
    public LimenKeyBindSettings(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core", 
                "Engine",
                "DeveloperSettings",
                "EnhancedInput",
                "InputCore",
                "UMG",
                
                "LimenCore",
                "LimenModularSettings", 
                "LimenModals",
                "LimenWidgets",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "CoreUObject",
                "Slate",
                "SlateCore",
                
                "LimenStorage",
                "LimenGameFramework",
            }
        );
    }
}