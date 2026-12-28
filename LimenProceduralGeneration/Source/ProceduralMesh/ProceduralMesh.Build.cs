using UnrealBuildTool;

public class ProceduralMesh : ModuleRules
{
    public ProceduralMesh(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core", 
                "CoreUObject",
                "Engine",
                
                "LimenCore", 
                "LimenGlobalRandomStream",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "Slate",
                "SlateCore",
                "LimenCore",
                "LimenProceduralGeneration"
            }
        );
    }
}