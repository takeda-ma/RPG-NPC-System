// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "NPCAnchorActor.generated.h"

/**
 * ANPCAnchorActor
 * 
 * World-placed actor that defines a named location for NPC schedules.
 * NPCs reference anchors by ID to know where to go for various activities.
 * 
 * Features:
 * - Unique anchor ID for schedule references
 * - Optional tags for filtering and categorization
 * - Visual debug display in editor
 * - Auto-registration with existence subsystem
 * 
 * Usage:
 * - Place in level at desired NPC destination
 * - Set unique AnchorId
 * - Reference AnchorId in NPC schedules and definitions
 */
UCLASS(BlueprintType, Blueprintable)
class NPCFRAMEWORK_API ANPCAnchorActor : public AActor
{
	GENERATED_BODY()

public:
	ANPCAnchorActor();

	// ==================== Anchor Properties ====================

	/** Unique identifier for this anchor (must be unique within the level) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Anchor")
	FName AnchorId;

	/** Display name for this anchor (editor only) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Anchor")
	FText DisplayName;

	/** Description of this anchor's purpose (editor only) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Anchor", meta = (MultiLine = true))
	FText Description;

	/** Tags for filtering and categorization */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Anchor")
	FGameplayTagContainer AnchorTags;

	/** Whether this anchor is currently active/valid */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Anchor")
	bool bIsActive = true;

	// ==================== Anchor Settings ====================

	/** Radius within which NPCs are considered "at" this anchor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Anchor|Settings", meta = (ClampMin = "0.0"))
	float ArrivalRadius = 50.0f;

	/** Optional facing direction for NPCs at this anchor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Anchor|Settings")
	bool bUseFacingDirection = false;

	/** Facing direction (only used if bUseFacingDirection is true) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Anchor|Settings", meta = (EditCondition = "bUseFacingDirection"))
	FRotator FacingDirection;

	/** Maximum number of NPCs that can use this anchor simultaneously */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Anchor|Settings", meta = (ClampMin = "0"))
	int32 MaxOccupants = 0; // 0 = unlimited

	// ==================== Debug Visualization ====================

#if WITH_EDITORONLY_DATA
	/** Color for debug visualization */
	UPROPERTY(EditAnywhere, Category = "NPC|Anchor|Debug")
	FColor DebugColor = FColor::Cyan;

	/** Whether to show debug visualization in editor */
	UPROPERTY(EditAnywhere, Category = "NPC|Anchor|Debug")
	bool bShowDebugVisualization = true;
#endif

	// ==================== AActor Interface ====================

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void PostEditMove(bool bFinished) override;
#endif

	// ==================== Query Methods ====================

	/**
	 * Get the transform for NPCs at this anchor.
	 * Uses facing direction if specified, otherwise uses actor rotation.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Anchor")
	FTransform GetAnchorTransform() const;

	/**
	 * Check if a location is within the arrival radius of this anchor.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Anchor")
	bool IsLocationAtAnchor(const FVector& Location) const;

	/**
	 * Get a random position within the arrival radius.
	 * Useful for adding variety to NPC positions.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Anchor")
	FVector GetRandomPositionAtAnchor(FRandomStream& RandomStream) const;

	/**
	 * Check if this anchor has a specific tag.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Anchor")
	bool HasTag(FGameplayTag Tag) const;

	/**
	 * Check if this anchor has any of the specified tags.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Anchor")
	bool HasAnyTags(const FGameplayTagContainer& TagContainer) const;

	/**
	 * Check if this anchor has all of the specified tags.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Anchor")
	bool HasAllTags(const FGameplayTagContainer& TagContainer) const;

protected:
	/** Register this anchor with the existence subsystem */
	void RegisterWithSubsystem();

	/** Unregister this anchor from the existence subsystem */
	void UnregisterFromSubsystem();

#if WITH_EDITOR
	/** Update debug visualization components */
	void UpdateDebugVisualization();
#endif

private:
#if WITH_EDITORONLY_DATA
	/** Scene component for visualization */
	UPROPERTY()
	TObjectPtr<class UBillboardComponent> SpriteComponent;

	/** Arrow component showing facing direction */
	UPROPERTY()
	TObjectPtr<class UArrowComponent> ArrowComponent;

	/** Sphere component showing arrival radius */
	UPROPERTY()
	TObjectPtr<class USphereComponent> RadiusComponent;
#endif
};
