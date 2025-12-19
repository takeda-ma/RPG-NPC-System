// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class NPCFrameworkEditor : ModuleRules
{
	public NPCFrameworkEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"NPCFramework"  // Runtime module dependency
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"UnrealEd",
			"AssetTools",
			"EditorSubsystem",
			"PropertyEditor",
			"Slate",
			"SlateCore",
			"InputCore"
		});
	}
}
