// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class LimenTools : ModuleRules
{
	public LimenTools(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"LimenInteraction",
				"LimenAbilitySystem",
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Slate",
				"SlateCore", 
				
				"LimenCore",
				"LimenStorage",
				"LimenSaveSystem",
			}
		);
	}
}
