using UnrealBuildTool;

public class LimenLevelTransitions : ModuleRules
{
    public LimenLevelTransitions(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "Engine",
                "DeveloperSettings",
                
                "LimenCore", 
                "LimenWidgets",
                "LimenGlobalRandomStream",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "CoreUObject",
                "Engine",
                "Slate",
                "SlateCore",
                "UMG",
                "RenderCore",
                "EnhancedInput",
                "MoviePlayer",
                "InputCore",
                
                "LimenCore",
                "LimenWidgets",
            }
        );
    }
}