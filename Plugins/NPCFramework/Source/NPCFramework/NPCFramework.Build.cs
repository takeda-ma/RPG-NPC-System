// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class NPCFramework : ModuleRules
{
	public NPCFramework(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.AddRange(new string[]
		{
			ModuleDirectory + "/Public",
			ModuleDirectory + "/Public/Time",
			ModuleDirectory + "/Public/Data",
			ModuleDirectory + "/Public/Existence",
			ModuleDirectory + "/Public/Visuals",
			ModuleDirectory + "/Public/Components",
			ModuleDirectory + "/Public/Interfaces",
			ModuleDirectory + "/Public/Settings"
		});

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Projects"
		});

		// Explicitly NO GameplayAbilities dependency - this plugin is GAS-free
	}
}
