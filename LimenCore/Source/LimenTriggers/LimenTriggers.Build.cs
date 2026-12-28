using UnrealBuildTool;

/// <summary>Build rules for the trigger runtime module.</summary>
public class LimenTriggers : ModuleRules
{
    /// <summary>Configures module dependencies for the target.</summary>
    public LimenTriggers(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "CoreUObject",
                "Engine",
                "Slate",
                "SlateCore",
                "LimenCore",
                "LimenNotifications"
            }
        );
    }
}