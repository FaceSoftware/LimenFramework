using UnrealBuildTool;

public class LimenThreadPool : ModuleRules
{
    public LimenThreadPool(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "CoreUObject",
                "DeveloperSettings",
                "Engine",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "Slate",
                "SlateCore",
                "AutomationTest", 
                
                "LimenCore",
            }
        );

        switch (Target.Type)
        {
            case TargetType.Game:
                PrivateDependencyModuleNames.Add("AutomationUtils");
                break;
            
            case TargetType.Editor:
                PrivateDependencyModuleNames.Add("AutomationUtilsEditor");
                break;
        }
    }
}