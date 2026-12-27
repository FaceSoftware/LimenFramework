using UnrealBuildTool;

public class ProceduralMaps : ModuleRules
{
    public ProceduralMaps(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "CoreUObject",
                "Engine",
                "GameplayTags",
                
                "LimenCore",
                "LimenLevelTransitions", 
                "LimenSaveSystem",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "Slate",
                "SlateCore",
                "NavigationSystem",
                
                "LimenGlobalRandomStream",
                "LimenProceduralGeneration",
                "ProceduralMesh",
            }
        );
    }
}