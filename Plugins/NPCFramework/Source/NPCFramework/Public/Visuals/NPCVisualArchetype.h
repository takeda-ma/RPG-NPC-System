// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Visuals/NPCVisualTypes.h"
#include "NPCVisualArchetype.generated.h"

/**
 * UNPCVisualArchetype
 * 
 * Data asset defining the visual representation options for an NPC.
 * Links an NPC to its Blueprint actor class and configures spawn/despawn behavior.
 * 
 * Each unique NPC type should have its own Visual Archetype that references
 * the appropriate Blueprint actor (e.g., BP_Lykan_The_Blacksmith).
 * 
 * Features:
 * - Direct Blueprint actor class reference
 * - Configurable spawn/despawn distances
 * - Optional pooling support for generic NPCs
 * - LOD and performance settings
 * 
 * Usage:
 * 1. Create in Content Browser: Right-click -> Miscellaneous -> Data Asset -> NPCVisualArchetype
 * 2. Set the NPC Actor Class to your NPC Blueprint
 * 3. Configure distance thresholds
 * 4. Reference from UNPCDefinition
 */
UCLASS(BlueprintType)
class NPCFRAMEWORK_API UNPCVisualArchetype : public UDataAsset
{
	GENERATED_BODY()

public:
	UNPCVisualArchetype();

	// ==================== Identity ====================

	/** Unique identifier for this archetype */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Identity")
	FName ArchetypeId;

	/** Display name for this archetype */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Identity")
	FText DisplayName;

	/** Description of this archetype (editor only) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Identity", meta = (MultiLine = true))
	FText Description;

	// ==================== Actor Class ====================

	/**
	 * The Blueprint class to spawn for this NPC.
	 * This should be your full NPC Blueprint (e.g., BP_Lykan_The_Blacksmith).
	 * The Blueprint should implement INPCVisualInterface.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Actor")
	TSoftClassPtr<AActor> NPCActorClass;

	/**
	 * Alternative actor class for interactive tier (V2).
	 * If not set, uses NPCActorClass for all tiers.
	 * Use this if you have a higher-detail version for close interaction.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Actor", AdvancedDisplay)
	TSoftClassPtr<AActor> InteractiveActorClass;

	// ==================== Distance Configuration ====================

	/** Distance thresholds for spawning/despawning */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Distance")
	FNPCVisualDistanceConfig DistanceConfig;

	// ==================== Pooling ====================

	/**
	 * Whether to use pooling for this archetype.
	 * Enable for generic NPCs (guards, townspeople) that share the same Blueprint.
	 * Disable for unique NPCs with specific state.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Pooling")
	bool bUsePooling = false;

	/**
	 * Number of actors to pre-spawn in pool.
	 * Only used if bUsePooling is true.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Pooling", meta = (EditCondition = "bUsePooling", ClampMin = "0", ClampMax = "50"))
	int32 PoolSize = 0;

	/**
	 * Maximum number of this archetype that can be visible at once.
	 * 0 = unlimited. Use to cap performance for common NPC types.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Pooling", meta = (ClampMin = "0"))
	int32 MaxVisibleCount = 0;

	// ==================== Performance ====================

	/**
	 * Priority for spawning when at visual limit.
	 * Higher priority NPCs spawn first when MaxVisibleCount is reached.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Performance", meta = (ClampMin = "0", ClampMax = "100"))
	int32 SpawnPriority = 50;

	/**
	 * Whether to use async loading for the actor class.
	 * Enable for large/complex Blueprints to avoid hitches.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Performance")
	bool bAsyncLoad = false;

	/**
	 * Minimum time (seconds) between spawn attempts for this archetype.
	 * Prevents rapid spawn/despawn cycling.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Performance", meta = (ClampMin = "0.0"))
	float SpawnCooldown = 0.5f;

	// ==================== Animation Defaults ====================

	/**
	 * Default animation state when spawned.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Animation")
	ENPCAnimationState DefaultAnimationState = ENPCAnimationState::Idle;

	/**
	 * Default movement speed (cm/s) for this archetype.
	 * Can be overridden by schedule segments.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Animation", meta = (ClampMin = "0.0"))
	float DefaultWalkSpeed = 200.0f;

	/**
	 * Run speed (cm/s) for this archetype.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Animation", meta = (ClampMin = "0.0"))
	float DefaultRunSpeed = 400.0f;

	// ==================== Validation ====================

	/**
	 * Check if this archetype is properly configured.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Visual")
	bool IsValid() const;

	/**
	 * Get the actor class to spawn (loads if needed).
	 * @param bForInteractive - If true, returns InteractiveActorClass if available
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Visual")
	UClass* GetActorClass(bool bForInteractive = false) const;

	/**
	 * Check if the actor class is loaded.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Visual")
	bool IsActorClassLoaded() const;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

	/** Validate the archetype configuration */
	UFUNCTION(CallInEditor, Category = "Validation")
	void ValidateArchetype();
#endif
};
