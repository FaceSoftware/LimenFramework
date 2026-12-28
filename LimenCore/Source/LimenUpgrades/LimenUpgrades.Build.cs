using UnrealBuildTool;

/// <summary>Build rules for the upgrade runtime module.</summary>
public class LimenUpgrades : ModuleRules
{
    /// <summary>Configures module dependencies for the target.</summary>
    public LimenUpgrades(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core", 
                "CoreUObject",
                "Engine",
                "NetCore",
                "LimenCore",
                "LimenSaveSystem",
                "LimenWidgets",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "Slate",
                "SlateCore",
                "UMG",

                "LimenGlobalRandomStream",
            }
        );
    }
}