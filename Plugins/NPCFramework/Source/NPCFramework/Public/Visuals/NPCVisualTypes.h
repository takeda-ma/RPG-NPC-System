// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "NPCVisualTypes.generated.h"

/**
 * Visual tier for NPC rendering.
 * Determines the level of detail and features enabled for an NPC visual.
 */
UENUM(BlueprintType)
enum class ENPCVisualTier : uint8
{
	/** No visual representation - existence only */
	V0_None UMETA(DisplayName = "V0 - None"),
	
	/** Standard visual - full actor with normal LOD */
	V1_Standard UMETA(DisplayName = "V1 - Standard"),
	
	/** Interactive visual - high detail for close interaction */
	V2_Interactive UMETA(DisplayName = "V2 - Interactive")
};

/**
 * Animation state for NPC actors.
 * Used to communicate desired animation state to Animation Blueprints.
 */
UENUM(BlueprintType)
enum class ENPCAnimationState : uint8
{
	/** Standing still, looking around */
	Idle UMETA(DisplayName = "Idle"),
	
	/** Moving to destination */
	Walking UMETA(DisplayName = "Walking"),
	
	/** Fast movement */
	Running UMETA(DisplayName = "Running"),
	
	/** Performing work animation */
	Working UMETA(DisplayName = "Working"),
	
	/** Sleep animation */
	Sleeping UMETA(DisplayName = "Sleeping"),
	
	/** Seated */
	Sitting UMETA(DisplayName = "Sitting"),
	
	/** In conversation */
	Talking UMETA(DisplayName = "Talking"),
	
	/** At shop counter / serving customers */
	Shopping UMETA(DisplayName = "Shopping"),
	
	/** Game-specific custom state */
	Custom UMETA(DisplayName = "Custom")
};

/**
 * Reason for visual spawn/despawn.
 * Used for debugging and event handling.
 */
UENUM(BlueprintType)
enum class ENPCVisualChangeReason : uint8
{
	/** Player entered spawn distance */
	DistanceSpawn UMETA(DisplayName = "Distance Spawn"),
	
	/** Player exited despawn distance */
	DistanceDespawn UMETA(DisplayName = "Distance Despawn"),
	
	/** Forced spawn via API */
	ForcedSpawn UMETA(DisplayName = "Forced Spawn"),
	
	/** Forced despawn via API */
	ForcedDespawn UMETA(DisplayName = "Forced Despawn"),
	
	/** NPC became inactive */
	NPCInactive UMETA(DisplayName = "NPC Inactive"),
	
	/** NPC became active */
	NPCActive UMETA(DisplayName = "NPC Active"),
	
	/** Interaction started */
	InteractionStart UMETA(DisplayName = "Interaction Start"),
	
	/** Interaction ended */
	InteractionEnd UMETA(DisplayName = "Interaction End"),
	
	/** Level streaming */
	Streaming UMETA(DisplayName = "Streaming")
};

/**
 * Configuration for visual tier distance thresholds.
 */
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCVisualDistanceConfig
{
	GENERATED_BODY()

	/** Distance at which to spawn the visual (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Distance", meta = (ClampMin = "100.0"))
	float SpawnDistance = 5000.0f;

	/** Distance at which to despawn the visual (cm) - should be > SpawnDistance for hysteresis */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Distance", meta = (ClampMin = "100.0"))
	float DespawnDistance = 6000.0f;

	/** Distance at which to promote to interactive tier (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Distance", meta = (ClampMin = "0.0"))
	float InteractiveDistance = 300.0f;

	FNPCVisualDistanceConfig()
		: SpawnDistance(5000.0f)
		, DespawnDistance(6000.0f)
		, InteractiveDistance(300.0f)
	{
	}

	/** Validate that distances are properly configured */
	bool IsValid() const
	{
		return DespawnDistance > SpawnDistance && InteractiveDistance < SpawnDistance;
	}
};

/**
 * Information about a spawned NPC visual.
 */
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCVisualInfo
{
	GENERATED_BODY()

	/** The NPC ID this visual represents */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	FGuid NPCId;

	/** The spawned actor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	TWeakObjectPtr<AActor> Actor;

	/** Current visual tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	ENPCVisualTier CurrentTier = ENPCVisualTier::V1_Standard;

	/** Time when the visual was spawned */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	double SpawnTime = 0.0;

	/** Whether the NPC is currently in interaction mode */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	bool bIsInteracting = false;

	FNPCVisualInfo()
		: CurrentTier(ENPCVisualTier::V1_Standard)
		, SpawnTime(0.0)
		, bIsInteracting(false)
	{
	}

	FNPCVisualInfo(const FGuid& InNPCId, AActor* InActor)
		: NPCId(InNPCId)
		, Actor(InActor)
		, CurrentTier(ENPCVisualTier::V1_Standard)
		, SpawnTime(0.0)
		, bIsInteracting(false)
	{
	}

	bool IsValid() const
	{
		return NPCId.IsValid() && Actor.IsValid();
	}
};

/**
 * Event data for visual spawn/despawn events.
 */
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCVisualEventData
{
	GENERATED_BODY()

	/** The NPC ID */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	FGuid NPCId;

	/** The actor (valid for spawn events, may be null for despawn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	TWeakObjectPtr<AActor> Actor;

	/** Reason for the change */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	ENPCVisualChangeReason Reason = ENPCVisualChangeReason::DistanceSpawn;

	/** Previous tier (for tier change events) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	ENPCVisualTier PreviousTier = ENPCVisualTier::V0_None;

	/** New tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	ENPCVisualTier NewTier = ENPCVisualTier::V0_None;

	FNPCVisualEventData() = default;
};

/**
 * Delegate fired when an NPC visual is spawned.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnNPCVisualSpawned, const FGuid&, NPCId, AActor*, Actor);

/**
 * Delegate fired when an NPC visual is despawned.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnNPCVisualDespawned, const FGuid&, NPCId, ENPCVisualChangeReason, Reason);

/**
 * Delegate fired when an NPC visual tier changes.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnNPCVisualTierChanged, const FGuid&, NPCId, ENPCVisualTier, OldTier, ENPCVisualTier, NewTier);

/**
 * Delegate fired when NPC animation state should change.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnNPCAnimationStateChanged, const FGuid&, NPCId, ENPCAnimationState, NewState);
