using UnrealBuildTool;

public class LimenLocomotion : ModuleRules
{
    public LimenLocomotion(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "CoreUObject",
                "Engine",
                "AIModule",
                "LimenCore",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "Slate",
                "SlateCore",
                "GameplayCameras",
                "EngineCameras",
                "NetCore",
                
                "PhysicsCore",
            }
        );
    }
}