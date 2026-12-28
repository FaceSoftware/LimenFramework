using UnrealBuildTool;

public class LimenStorage : ModuleRules
{
    public LimenStorage(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core", 
                "CoreUObject",
                "Engine",
                "LimenSaveSystem",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "ApplicationCore",
                "Slate",
                "SlateCore", 
                
                "LimenCore",
            }
        );
    }
}