// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/**
 * NPCFramework Editor Module
 * 
 * Provides editor utilities for the NPC Framework:
 * - NPC ID generation
 * - Asset validation
 * - Custom property editors
 * - Anchor visualization
 */
class FNPCFrameworkEditorModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/**
	 * Singleton-like access to this module's interface.
	 *
	 * @return Returns singleton instance, loading the module on demand if needed
	 */
	static FNPCFrameworkEditorModule& Get()
	{
		return FModuleManager::LoadModuleChecked<FNPCFrameworkEditorModule>("NPCFrameworkEditor");
	}

	/**
	 * Checks to see if this module is loaded and ready.
	 *
	 * @return True if the module is loaded and ready to use
	 */
	static bool IsAvailable()
	{
		return FModuleManager::Get().IsModuleLoaded("NPCFrameworkEditor");
	}
};
