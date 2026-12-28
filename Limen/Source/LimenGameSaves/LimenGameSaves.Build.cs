using UnrealBuildTool;

public class LimenGameSaves : ModuleRules
{
    public LimenGameSaves(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "CoreUObject",
                "Engine",
                "LimenSaveSystem",
                "DeveloperSettings",
                "LimenModals",
                "LimenHints",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "Slate",
                "SlateCore",
                "LimenCore", 
                "LimenInteraction", 
                "LimenObjectives",
                "LimenTools",
                "LimenWeapons", 
                "LimenLevels", 
                "LimenThreadPool",
            }
        );
    }
}
