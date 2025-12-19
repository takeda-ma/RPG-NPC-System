// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Existence/NPCExistenceTypes.h"
#include "Visuals/NPCVisualTypes.h"
#include "NPCVisualInterface.generated.h"

class UNPCDefinition;

/**
 * Interface for NPC visual actors.
 * 
 * Implement this interface in your NPC Blueprint actors (e.g., BP_Lykan_The_Blacksmith)
 * to receive callbacks from the NPC Visual Subsystem.
 * 
 * This interface follows SRP - it only handles communication between the visual subsystem
 * and the actor. The actor is responsible for deciding how to respond to these callbacks.
 * 
 * Usage in Blueprint:
 * 1. Add this interface to your NPC Blueprint's Class Settings → Interfaces
 * 2. Implement the interface events in your Blueprint
 * 3. The Visual Subsystem will call these when appropriate
 */
UINTERFACE(MinimalAPI, Blueprintable)
class UNPCVisualInterface : public UInterface
{
	GENERATED_BODY()
};

class NPCFRAMEWORK_API INPCVisualInterface
{
	GENERATED_BODY()

public:
	// ==================== Initialization ====================

	/**
	 * Called when the visual is spawned and linked to an NPC definition.
	 * Use this to initialize the actor with NPC-specific data.
	 * 
	 * @param Definition - The NPC definition this visual represents
	 * @param NPCId - The unique NPC identifier
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
	void InitializeFromDefinition(UNPCDefinition* Definition, const FGuid& NPCId);

	// ==================== Schedule Events ====================

	/**
	 * Called when the NPC's schedule segment changes.
	 * Use this to update movement targets and animation states.
	 * 
	 * @param NewSegmentType - The new schedule segment type
	 * @param TargetLocation - The target location for this segment (e.g., anchor position)
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
	void OnScheduleSegmentChanged(ENPCSegmentType NewSegmentType, const FVector& TargetLocation);

	/**
	 * Called to update the NPC's target location.
	 * The actor should use NavMesh to move to this location.
	 * 
	 * @param TargetLocation - The world location to move to
	 * @param bShouldRun - Whether to run instead of walk
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
	void SetTargetLocation(const FVector& TargetLocation, bool bShouldRun);

	// ==================== Tier Events ====================

	/**
	 * Called when the visual tier changes (e.g., entering/exiting interaction mode).
	 * Use this to adjust LOD, enable/disable features, etc.
	 * 
	 * @param NewTier - The new visual tier
	 * @param OldTier - The previous visual tier
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
	void OnVisualTierChanged(ENPCVisualTier NewTier, ENPCVisualTier OldTier);

	// ==================== Interaction Events ====================

	/**
	 * Called when the player starts interacting with this NPC.
	 * Use this to face the player, stop movement, enter conversation mode, etc.
	 * 
	 * @param InteractingActor - The actor that started the interaction (usually player)
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
	void OnInteractionStarted(AActor* InteractingActor);

	/**
	 * Called when the player stops interacting with this NPC.
	 * Use this to resume normal behavior.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
	void OnInteractionEnded();

	// ==================== Lifecycle Events ====================

	/**
	 * Called just before the visual is despawned.
	 * Use this for cleanup, saving state, etc.
	 * 
	 * @param Reason - Why the visual is being despawned
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
	void OnDespawning(ENPCVisualChangeReason Reason);

	// ==================== Queries ====================

	/**
	 * Get the NPC ID this visual represents.
	 * 
	 * @return The NPC's unique identifier
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
	FGuid GetNPCId() const;

	/**
	 * Get the current animation state.
	 * 
	 * @return The current animation state
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
	ENPCAnimationState GetCurrentAnimationState() const;

	/**
	 * Check if the NPC is currently moving.
	 * 
	 * @return True if the NPC is moving to a target
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
	bool IsMoving() const;

	/**
	 * Check if the NPC is currently in interaction mode.
	 * 
	 * @return True if the NPC is being interacted with
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
	bool IsInteracting() const;
};
