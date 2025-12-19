// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Visuals/NPCVisualArchetype.h"
#include "NPCDefinition.generated.h"

class UNPCScheduleAsset;

/**
 * UNPCDefinition
 * 
 * Primary Data Asset for defining an NPC's identity and data references.
 * This is the main authoring asset for designers to create NPCs.
 * 
 * Features:
 * - Unique stable identifier (FGuid) for save/load and lookups
 * - References to schedule, dialogue, quest, and shop data
 * - Visual archetype reference for spawning
 * - Home and work anchor references
 * - Gameplay tags for filtering and conditions
 * 
 * Usage:
 * - Create in Content Browser: Right-click -> Miscellaneous -> Data Asset -> NPCDefinition
 * - Register with Asset Manager for automatic discovery
 * - Referenced by UNPCExistenceSubsystem for NPC management
 */
UCLASS(BlueprintType)
class NPCFRAMEWORK_API UNPCDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UNPCDefinition();

	// ==================== Identity ====================

	/** Unique identifier for this NPC (auto-generated if empty) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Identity")
	FGuid NPCId;

	/** Display name shown to players */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Identity")
	FText DisplayName;

	/** Internal name for debugging and lookups */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Identity")
	FName InternalName;

	/** Description of this NPC (editor only) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Identity", meta = (MultiLine = true))
	FText Description;

	/** Tags for filtering and categorization */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Identity")
	FGameplayTagContainer Tags;

	// ==================== Schedule ====================

	/** Schedule asset defining this NPC's daily routine */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Schedule")
	TSoftObjectPtr<UNPCScheduleAsset> ScheduleAsset;

	/** Home anchor ID (where NPC sleeps/lives) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Schedule")
	FName HomeAnchorId;

	/** Work anchor ID (where NPC works during the day) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Schedule")
	FName WorkAnchorId;

	/** District/region this NPC belongs to */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Schedule")
	FName DistrictId;

	// ==================== Data References ====================

	/** DataTable row handle for dialogue data */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Data")
	FDataTableRowHandle DialogueHandle;

	/** DataTable row handle for quest data */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Data")
	FDataTableRowHandle QuestHandle;

	/** DataTable row handle or asset for shop data */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Data")
	FDataTableRowHandle ShopHandle;

	/** Soft reference to shop data asset (alternative to DataTable) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Data")
	TSoftObjectPtr<UDataAsset> ShopAsset;

	// ==================== Visuals ====================

	/** Visual archetype ID for spawning the correct visual representation */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Visuals")
	FName VisualArchetypeId;

	/** Direct reference to visual archetype asset (alternative to ID lookup) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Visuals")
	TSoftObjectPtr<UNPCVisualArchetype> VisualArchetype;

	// ==================== Flags ====================

	/** Whether this NPC can be talked to */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Flags")
	bool bIsTalkable = true;

	/** Whether this NPC has a shop */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Flags")
	bool bHasShop = false;

	/** Whether this NPC can give quests */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Flags")
	bool bCanGiveQuests = false;

	/** Whether this NPC is essential (cannot be removed/killed) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Flags")
	bool bIsEssential = false;

	/** Whether this NPC starts active in the world */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Flags")
	bool bStartsActive = true;

	// ==================== UPrimaryDataAsset Interface ====================

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	// ==================== Query Methods ====================

	/**
	 * Get the NPC ID, generating one if needed.
	 * Note: In editor, this will mark the asset dirty if a new ID is generated.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Definition")
	FGuid GetOrGenerateNPCId();

	/**
	 * Check if this NPC has valid dialogue data.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Definition")
	bool HasDialogue() const;

	/**
	 * Check if this NPC has valid quest data.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Definition")
	bool HasQuest() const;

	/**
	 * Check if this NPC has valid shop data.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Definition")
	bool HasShop() const;

	/**
	 * Check if this NPC has a valid schedule.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Definition")
	bool HasSchedule() const;

	/**
	 * Check if this NPC has a valid visual archetype.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Definition")
	bool HasVisualArchetype() const;

	// ==================== Editor Methods ====================

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	
	/** Generate a new NPC ID if one doesn't exist */
	UFUNCTION(CallInEditor, Category = "NPC|Editor")
	void GenerateNPCId();

	/** Validate the NPC definition for common issues */
	UFUNCTION(CallInEditor, Category = "Validation")
	void ValidateDefinition();
#endif
};
