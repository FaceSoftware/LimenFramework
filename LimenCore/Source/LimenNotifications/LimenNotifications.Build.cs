using UnrealBuildTool;

public class LimenNotifications : ModuleRules
{
    public LimenNotifications(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core", 
                "LimenSaveSystem",
                "CoreUObject",
                "Engine",
                "LimenWidgets",
                "UMG",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "Slate",
                "SlateCore",
                "LimenCore",
            }
        );
    }
}