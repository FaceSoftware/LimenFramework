using UnrealBuildTool;

public class LimenGameFramework : ModuleRules
{
    public LimenGameFramework(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core", 
                "Engine",
                "LimenCore",
                "AIModule",
                "GameplayTags",
                "UMG",
                "LimenWidgets",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "CoreUObject",
                "Engine",
                "Slate",
                "SlateCore",
                "EnhancedInput", 
                "NetCore",
                "OnlineSubsystem",
                "OnlineSubsystemUtils",
                
                "LimenNotifications",
                "LimenLocomotion", 
                "LimenAbilitySystem",
                "LimenLevelTransitions",
                "LimenUpgrades",
            }
        );
    }
}