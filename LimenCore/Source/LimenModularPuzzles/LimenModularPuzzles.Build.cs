using UnrealBuildTool;

public class LimenModularPuzzles : ModuleRules
{
    public LimenModularPuzzles(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "CoreUObject",
                "Engine",
                
                "LimenCore",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "NetCore",
                "Slate",
                "SlateCore"
            }
        );
    }
}