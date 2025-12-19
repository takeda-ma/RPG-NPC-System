// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Time/GameClockTypes.h"
#include "Existence/NPCExistenceTypes.h"
#include "NPCFrameworkSettings.generated.h"

/**
 * NPCFramework Plugin Settings
 * 
 * Configure the NPC Framework plugin behavior through Project Settings.
 * Access via: Project Settings -> Plugins -> NPC Framework
 */
UCLASS(config=Game, defaultconfig, meta=(DisplayName="NPC Framework"))
class NPCFRAMEWORK_API UNPCFrameworkSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UNPCFrameworkSettings();

	// ==================== Time System Settings ====================

	/**
	 * If true, use the built-in GameClockSubsystem for time management.
	 * If false, you must provide your own time source via CustomTimeSourceClass.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (DisplayName = "Use Built-in Game Clock"))
	bool bUseBuiltInGameClock = true;

	/**
	 * Custom time source class to use instead of the built-in GameClockSubsystem.
	 * Must implement INPCTimeSource interface.
	 * Only used if bUseBuiltInGameClock is false.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (DisplayName = "Custom Time Source Class", EditCondition = "!bUseBuiltInGameClock"))
	TSoftClassPtr<UObject> CustomTimeSourceClass;

	/**
	 * Default time configuration for the built-in GameClockSubsystem.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Time|Default Clock", meta = (DisplayName = "Default Clock Configuration", EditCondition = "bUseBuiltInGameClock"))
	FGameClockConfig DefaultClockConfig;

	/**
	 * Starting date/time when a new game begins.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Time|Default Clock", meta = (DisplayName = "Starting Date/Time", EditCondition = "bUseBuiltInGameClock"))
	FGameDateTime StartingDateTime;

	// ==================== Existence System Settings ====================

	/**
	 * Configuration for existence tier distances and behavior.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Existence", meta = (DisplayName = "Existence Tier Configuration"))
	FNPCExistenceTierConfig ExistenceTierConfig;

	/**
	 * Size of spatial hash cells in centimeters.
	 * Smaller values = more precise queries but more memory.
	 * Larger values = less memory but coarser queries.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Existence", meta = (DisplayName = "Spatial Cell Size", ClampMin = "100", ClampMax = "10000"))
	int32 SpatialCellSize = 1000;

	/**
	 * Maximum number of NPCs to process per frame during event heap processing.
	 * Higher values = faster catch-up but potential frame hitches.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Existence", meta = (DisplayName = "Max Events Per Frame", ClampMin = "1", ClampMax = "100"))
	int32 MaxEventsPerFrame = 10;

	// ==================== Visual System Settings ====================

	/**
	 * Number of V1 (Proxy) NPC actors to pre-spawn in the pool.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Visuals|Pooling", meta = (DisplayName = "Proxy Pool Size", ClampMin = "0", ClampMax = "200"))
	int32 ProxyPoolSize = 50;

	/**
	 * Number of V2 (Interactive) NPC actors to pre-spawn in the pool.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Visuals|Pooling", meta = (DisplayName = "Interactive Pool Size", ClampMin = "0", ClampMax = "100"))
	int32 InteractivePoolSize = 20;

	/**
	 * Number of V3 (High-Fidelity) NPC actors to pre-spawn in the pool.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Visuals|Pooling", meta = (DisplayName = "High-Fidelity Pool Size", ClampMin = "0", ClampMax = "20"))
	int32 HighFidelityPoolSize = 5;

	/**
	 * How often to evaluate visual tier changes (in seconds).
	 * Lower values = more responsive but higher CPU cost.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Visuals|Performance", meta = (DisplayName = "Tier Evaluation Interval", ClampMin = "0.1", ClampMax = "5.0"))
	float TierEvaluationInterval = 0.5f;

	/**
	 * Default distance thresholds for visual tier promotion/demotion.
	 * These can be overridden per-archetype in UNPCVisualArchetype.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Visuals|Distances", meta = (DisplayName = "V1 Promote Distance", ClampMin = "100", ClampMax = "10000"))
	float DefaultV1PromoteDistance = 2500.0f;

	UPROPERTY(Config, EditAnywhere, Category = "Visuals|Distances", meta = (DisplayName = "V1 Demote Distance", ClampMin = "100", ClampMax = "10000"))
	float DefaultV1DemoteDistance = 3000.0f;

	UPROPERTY(Config, EditAnywhere, Category = "Visuals|Distances", meta = (DisplayName = "V2 Promote Distance", ClampMin = "100", ClampMax = "5000"))
	float DefaultV2PromoteDistance = 800.0f;

	UPROPERTY(Config, EditAnywhere, Category = "Visuals|Distances", meta = (DisplayName = "V2 Demote Distance", ClampMin = "100", ClampMax = "5000"))
	float DefaultV2DemoteDistance = 1000.0f;

	// ==================== Asset Discovery Settings ====================

	/**
	 * Content paths to scan for NPC Definition assets.
	 * Used by Asset Manager for automatic discovery.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Assets", meta = (DisplayName = "NPC Definition Paths", RelativeToGameContentDir))
	TArray<FDirectoryPath> NPCDefinitionPaths;

	/**
	 * Content paths to scan for NPC Schedule assets.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Assets", meta = (DisplayName = "NPC Schedule Paths", RelativeToGameContentDir))
	TArray<FDirectoryPath> NPCSchedulePaths;

	/**
	 * Content paths to scan for NPC Visual Archetype assets.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Assets", meta = (DisplayName = "Visual Archetype Paths", RelativeToGameContentDir))
	TArray<FDirectoryPath> VisualArchetypePaths;

	// ==================== Debug Settings ====================

	/**
	 * Enable debug logging for the NPC Framework.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Debug", meta = (DisplayName = "Enable Debug Logging"))
	bool bEnableDebugLogging = false;

	/**
	 * Draw debug visualization for NPC positions and tiers.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Debug", meta = (DisplayName = "Draw Debug Visuals"))
	bool bDrawDebugVisuals = false;

	// ==================== UDeveloperSettings Interface ====================

	/** Gets the settings container name for the settings, either Project or Editor */
	virtual FName GetContainerName() const override { return TEXT("Project"); }

	/** Gets the category for the settings, some high level grouping like, Editor, Move, Appearance */
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	/** The unique name for your section of settings, uses the class's FName */
	virtual FName GetSectionName() const override { return TEXT("NPC Framework"); }

#if WITH_EDITOR
	/** Gets the section text, uses the classes DisplayName by default */
	virtual FText GetSectionText() const override;

	/** Gets the description for the section, uses the classes ToolTip by default */
	virtual FText GetSectionDescription() const override;
#endif

	// ==================== Static Accessors ====================

	/** Get the settings instance (read-only) */
	static const UNPCFrameworkSettings* Get();

	/** Get the mutable settings instance */
	static UNPCFrameworkSettings* GetMutable();
};
