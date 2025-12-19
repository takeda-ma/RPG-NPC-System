// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/**
 * NPCFramework Module
 * 
 * Event-driven NPC existence and visual tiering system for talkable NPCs.
 * Supports 500-1000 NPCs with Stardew Valley-style scheduling.
 * 
 * Key Features:
 * - Flexible time system (injectable or standalone GameClock)
 * - Event-driven schedule updates (no per-second ticking)
 * - Tiered visual spawning with pooling (V0-V3)
 * - GAS-free design (no GameplayAbilities dependency)
 * - Data-driven NPC definitions via Primary Data Assets
 */
class NPCFRAMEWORK_API FNPCFrameworkModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/**
	 * Singleton-like access to this module's interface.
	 * Beware of calling this during the shutdown phase, though.
	 * Your module might have been unloaded already.
	 *
	 * @return Returns singleton instance, loading the module on demand if needed
	 */
	static FNPCFrameworkModule& Get()
	{
		return FModuleManager::LoadModuleChecked<FNPCFrameworkModule>("NPCFramework");
	}

	/**
	 * Checks to see if this module is loaded and ready.
	 *
	 * @return True if the module is loaded and ready to use
	 */
	static bool IsAvailable()
	{
		return FModuleManager::Get().IsModuleLoaded("NPCFramework");
	}
};
