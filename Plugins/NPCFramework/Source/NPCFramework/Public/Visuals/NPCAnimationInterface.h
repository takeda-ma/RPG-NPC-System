// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Visuals/NPCVisualTypes.h"
#include "Existence/NPCExistenceTypes.h"
#include "NPCAnimationInterface.generated.h"

/**
 * Interface for NPC Animation Blueprints.
 * 
 * Implement this interface in your Animation Blueprints to receive animation state
 * changes from the NPC system. This provides a clean separation between the NPC
 * logic and animation logic.
 * 
 * The Animation Blueprint is responsible for:
 * - Maintaining the state machine
 * - Transitioning between animations
 * - Blending animations appropriately
 * 
 * The NPC system only tells the AnimBP what state to be in, not how to animate.
 * 
 * Usage in Animation Blueprint:
 * 1. Add this interface to your AnimBP's Class Settings → Interfaces
 * 2. Implement SetAnimationState to update your state machine variable
 * 3. Use GetAnimationState in your state machine transitions
 */
UINTERFACE(MinimalAPI, Blueprintable)
class UNPCAnimationInterface : public UInterface
{
	GENERATED_BODY()
};

class NPCFRAMEWORK_API INPCAnimationInterface
{
	GENERATED_BODY()

public:
	// ==================== State Management ====================

	/**
	 * Set the desired animation state.
	 * The Animation Blueprint should transition to this state.
	 * 
	 * @param NewState - The animation state to transition to
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Animation")
	void SetAnimationState(ENPCAnimationState NewState);

	/**
	 * Get the current animation state.
	 * 
	 * @return The current animation state
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Animation")
	ENPCAnimationState GetAnimationState() const;

	// ==================== Movement ====================

	/**
	 * Set the movement speed for locomotion blending.
	 * 
	 * @param Speed - Current movement speed in cm/s
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Animation")
	void SetMovementSpeed(float Speed);

	/**
	 * Set whether the NPC is moving.
	 * Used for locomotion state machine.
	 * 
	 * @param bMoving - True if the NPC is currently moving
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Animation")
	void SetIsMoving(bool bMoving);

	// ==================== Interaction ====================

	/**
	 * Set whether the NPC is in interaction/conversation mode.
	 * May trigger special idle animations or face tracking.
	 * 
	 * @param bInteracting - True if in interaction mode
	 * @param InteractionTarget - The actor being interacted with (for look-at)
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Animation")
	void SetInteractionMode(bool bInteracting, AActor* InteractionTarget);

	// ==================== Custom States ====================

	/**
	 * Set a custom animation state by name.
	 * Use this for game-specific animations not covered by ENPCAnimationState.
	 * 
	 * @param StateName - Name of the custom state
	 * @param bActive - Whether to activate or deactivate the state
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Animation")
	void SetCustomState(FName StateName, bool bActive);

	/**
	 * Play a one-shot animation montage.
	 * 
	 * @param Montage - The montage to play
	 * @param PlayRate - Playback rate
	 * @return True if the montage started playing
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Animation")
	bool PlayAnimationMontage(UAnimMontage* Montage, float PlayRate = 1.0f);

	/**
	 * Stop any currently playing montage.
	 * 
	 * @param BlendOutTime - Time to blend out
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Animation")
	void StopAnimationMontage(float BlendOutTime = 0.25f);
};

/**
 * Helper functions for mapping between schedule segments and animation states.
 */
namespace NPCAnimationHelpers
{
	/**
	 * Map a schedule segment type to an animation state.
	 * 
	 * @param SegmentType - The schedule segment type
	 * @return The corresponding animation state
	 */
	inline ENPCAnimationState MapSegmentToAnimState(ENPCSegmentType SegmentType)
	{
		switch (SegmentType)
		{
		case ENPCSegmentType::IdleAtAnchor:
			return ENPCAnimationState::Idle;
		case ENPCSegmentType::WalkRoute:
			return ENPCAnimationState::Walking;
		case ENPCSegmentType::WorkLoop:
			return ENPCAnimationState::Working;
		case ENPCSegmentType::Sleep:
			return ENPCAnimationState::Sleeping;
		case ENPCSegmentType::ShopKeeping:
			return ENPCAnimationState::Shopping;
		case ENPCSegmentType::Custom:
			return ENPCAnimationState::Custom;
		default:
			return ENPCAnimationState::Idle;
		}
	}

	/**
	 * Get a display name for an animation state.
	 * 
	 * @param State - The animation state
	 * @return Human-readable name
	 */
	inline FString GetAnimationStateName(ENPCAnimationState State)
	{
		switch (State)
		{
		case ENPCAnimationState::Idle:     return TEXT("Idle");
		case ENPCAnimationState::Walking:  return TEXT("Walking");
		case ENPCAnimationState::Running:  return TEXT("Running");
		case ENPCAnimationState::Working:  return TEXT("Working");
		case ENPCAnimationState::Sleeping: return TEXT("Sleeping");
		case ENPCAnimationState::Sitting:  return TEXT("Sitting");
		case ENPCAnimationState::Talking:  return TEXT("Talking");
		case ENPCAnimationState::Shopping: return TEXT("Shopping");
		case ENPCAnimationState::Custom:   return TEXT("Custom");
		default:                           return TEXT("Unknown");
		}
	}
}
