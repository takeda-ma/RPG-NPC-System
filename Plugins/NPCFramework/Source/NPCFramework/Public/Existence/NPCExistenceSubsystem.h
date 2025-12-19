// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Existence/NPCExistenceTypes.h"
#include "NPCExistenceSubsystem.generated.h"

class UNPCDefinition;
class UNPCScheduleAsset;
class UNPCRouteAsset;
class ANPCAnchorActor;
class UGameClockSubsystem;

/**
 * Delegate fired when an NPC's existence state changes.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnNPCStateChanged, const FGuid&, NPCId, const FNPCRecord&, Record);

/**
 * Delegate fired when an NPC's schedule segment changes.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnNPCSegmentChanged, const FGuid&, NPCId, int32, OldSegmentIndex, int32, NewSegmentIndex);

/**
 * UNPCExistenceSubsystem
 * 
 * Core subsystem managing NPC existence data and schedule-driven behavior.
 * This is the authoritative source for "where is this NPC and what are they doing?"
 * 
 * Features:
 * - Manages NPC records (position, schedule state, flags)
 * - Event-driven schedule transitions via min-heap
 * - Analytic transform evaluation (no per-NPC ticking)
 * - Anchor registry for world locations
 * - Spatial queries for nearby NPCs
 * 
 * Key Design Principles:
 * - No per-second ticking for all NPCs
 * - Event-driven updates only
 * - On-demand transform evaluation
 * - GAS-free (no ASC, no GameplayEffects)
 * 
 * Usage:
 *   UNPCExistenceSubsystem* Existence = GetWorld()->GetSubsystem<UNPCExistenceSubsystem>();
 *   FTransform Transform = Existence->EvaluateTransformAtTime(NPCId, GameTime);
 *   Existence->InvalidatePlanForNPC(NPCId);
 */
UCLASS()
class NPCFRAMEWORK_API UNPCExistenceSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UNPCExistenceSubsystem();

	// ==================== UWorldSubsystem Interface ====================

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	// ==================== NPC Definition Management ====================

	/**
	 * Register an NPC definition with the subsystem.
	 * Creates a runtime record for the NPC.
	 * @param Definition - The NPC definition to register
	 * @return True if registration succeeded
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	bool RegisterNPCDefinition(UNPCDefinition* Definition);

	/**
	 * Unregister an NPC from the subsystem.
	 * @param NPCId - The NPC to unregister
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	void UnregisterNPC(const FGuid& NPCId);

	/**
	 * Get an NPC definition by ID.
	 * @param NPCId - The NPC ID to look up
	 * @return The definition, or nullptr if not found
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	UNPCDefinition* GetNPCDefinition(const FGuid& NPCId) const;

	/**
	 * Get an NPC record by ID.
	 * @param NPCId - The NPC ID to look up
	 * @return Pointer to the record, or nullptr if not found
	 */
	const FNPCRecord* GetNPCRecord(const FGuid& NPCId) const;

	/**
	 * Get a mutable NPC record by ID.
	 * Use with caution - prefer using subsystem methods to modify state.
	 */
	FNPCRecord* GetNPCRecordMutable(const FGuid& NPCId);

	/**
	 * Get all registered NPC IDs.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	TArray<FGuid> GetAllNPCIds() const;

	/**
	 * Get the number of registered NPCs.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	int32 GetNPCCount() const { return NPCRecords.Num(); }

	// ==================== Transform Evaluation ====================

	/**
	 * Evaluate an NPC's transform at a given game time.
	 * This is the primary method for getting NPC positions.
	 * @param NPCId - The NPC to evaluate
	 * @param GameTimeSeconds - Game time in seconds
	 * @return The evaluated transform
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	FTransform EvaluateTransformAtTime(const FGuid& NPCId, double GameTimeSeconds) const;

	/**
	 * Evaluate an NPC's transform at the current game time.
	 * @param NPCId - The NPC to evaluate
	 * @return The evaluated transform
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	FTransform EvaluateCurrentTransform(const FGuid& NPCId) const;

	/**
	 * Get the current segment type for an NPC.
	 * @param NPCId - The NPC to query
	 * @return The segment type, or IdleAtAnchor if not found
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	ENPCSegmentType GetCurrentSegmentType(const FGuid& NPCId) const;

	// ==================== Schedule Management ====================

	/**
	 * Invalidate and rebuild an NPC's daily plan.
	 * Call this when conditions change (quest state, etc.)
	 * @param NPCId - The NPC to update
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	void InvalidatePlanForNPC(const FGuid& NPCId);

	/**
	 * Invalidate plans for all NPCs affected by a quest change.
	 * @param QuestId - The quest that changed
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	void NotifyQuestStageChanged(FName QuestId);

	/**
	 * Fast-forward an NPC's schedule to the current time.
	 * Updates segment index and start time.
	 * @param NPCId - The NPC to update
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	void FastForwardToNow(const FGuid& NPCId);

	// ==================== State Flags ====================

	/**
	 * Set a state flag on an NPC.
	 * @param NPCId - The NPC to modify
	 * @param FlagName - Name of the flag
	 * @param Value - Value to set
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	void SetNPCStateFlag(const FGuid& NPCId, FName FlagName, int32 Value);

	/**
	 * Get a state flag from an NPC.
	 * @param NPCId - The NPC to query
	 * @param FlagName - Name of the flag
	 * @return The flag value, or 0 if not found
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	int32 GetNPCStateFlag(const FGuid& NPCId, FName FlagName) const;

	/**
	 * Set an NPC's active state.
	 * Inactive NPCs are not evaluated or spawned.
	 * @param NPCId - The NPC to modify
	 * @param bActive - Whether the NPC should be active
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	void SetNPCActive(const FGuid& NPCId, bool bActive);

	/**
	 * Check if an NPC is active.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	bool IsNPCActive(const FGuid& NPCId) const;

	// ==================== Anchor Registry ====================

	/**
	 * Register an anchor with the subsystem.
	 * @param Anchor - The anchor actor to register
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	void RegisterAnchor(ANPCAnchorActor* Anchor);

	/**
	 * Unregister an anchor from the subsystem.
	 * @param AnchorId - The anchor ID to unregister
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	void UnregisterAnchor(FName AnchorId);

	/**
	 * Get an anchor's transform by ID.
	 * @param AnchorId - The anchor to look up
	 * @param OutTransform - The anchor's transform
	 * @return True if the anchor was found
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	bool GetAnchorTransform(FName AnchorId, FTransform& OutTransform) const;

	/**
	 * Get all registered anchor IDs.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	TArray<FName> GetAllAnchorIds() const;

	// ==================== Spatial Queries ====================

	/**
	 * Find all NPCs within a radius of a location.
	 * @param Location - Center of the query
	 * @param Radius - Search radius in cm
	 * @param bActiveOnly - Only return active NPCs
	 * @return Array of query results sorted by distance
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	TArray<FNPCSpatialQueryResult> FindNPCsInRadius(const FVector& Location, float Radius, bool bActiveOnly = true) const;

	/**
	 * Find the nearest NPC to a location.
	 * @param Location - Query location
	 * @param MaxRadius - Maximum search radius
	 * @param bActiveOnly - Only consider active NPCs
	 * @param OutResult - The nearest NPC result
	 * @return True if an NPC was found
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	bool FindNearestNPC(const FVector& Location, float MaxRadius, bool bActiveOnly, FNPCSpatialQueryResult& OutResult) const;

	// ==================== Event Processing ====================

	/**
	 * Process pending events up to the current time.
	 * Called automatically by the subsystem.
	 */
	void ProcessPendingEvents();

	/**
	 * Get the number of pending events in the queue.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence")
	int32 GetPendingEventCount() const { return EventHeap.Num(); }

	// ==================== Events ====================

	/** Fired when an NPC's state changes */
	UPROPERTY(BlueprintAssignable, Category = "NPC|Existence|Events")
	FOnNPCStateChanged OnNPCStateChanged;

	/** Fired when an NPC's schedule segment changes */
	UPROPERTY(BlueprintAssignable, Category = "NPC|Existence|Events")
	FOnNPCSegmentChanged OnNPCSegmentChanged;

	// ==================== Save/Load ====================

	/**
	 * Get all NPC records for saving.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence|Save")
	TArray<FNPCRecord> GetAllRecordsForSave() const;

	/**
	 * Load NPC records from save data.
	 * @param Records - The records to load
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Existence|Save")
	void LoadRecordsFromSave(const TArray<FNPCRecord>& Records);

protected:
	// ==================== Internal Data ====================

	/** Map of NPC ID to runtime record */
	UPROPERTY()
	TMap<FGuid, FNPCRecord> NPCRecords;

	/** Map of NPC ID to definition asset */
	UPROPERTY()
	TMap<FGuid, TObjectPtr<UNPCDefinition>> NPCDefinitions;

	/** Map of anchor ID to anchor data */
	TMap<FName, FNPCAnchorData> AnchorRegistry;

	/** Event heap for schedule transitions */
	TArray<FNPCEvent> EventHeap;

	/** Cached reference to game clock */
	UPROPERTY()
	TObjectPtr<UGameClockSubsystem> GameClock;

	/** Existence tier configuration */
	UPROPERTY()
	FNPCExistenceTierConfig TierConfig;

	// ==================== Internal Methods ====================

	/**
	 * Build a daily plan for an NPC from their schedule.
	 */
	FNPCPlan BuildPlanForNPC(const FGuid& NPCId, int32 Season, int32 DayOfWeek) const;

	/**
	 * Schedule the next event for an NPC.
	 */
	void ScheduleNextEvent(const FGuid& NPCId);

	/**
	 * Process a single NPC event.
	 */
	void ProcessNPCEvent(const FNPCEvent& Event);

	/**
	 * Advance an NPC to the next segment.
	 */
	void AdvanceToNextSegment(const FGuid& NPCId);

	/**
	 * Evaluate transform for an idle segment.
	 */
	FTransform EvaluateIdleTransform(const FNPCRecord& Record, const FNPCPlanSegment& Segment) const;

	/**
	 * Evaluate transform for a walk segment.
	 */
	FTransform EvaluateWalkTransform(const FNPCRecord& Record, const FNPCPlanSegment& Segment, double GameTime) const;

	/**
	 * Evaluate transform for a work segment.
	 */
	FTransform EvaluateWorkTransform(const FNPCRecord& Record, const FNPCPlanSegment& Segment, double GameTime) const;

	/**
	 * Get the current game time from the clock subsystem.
	 */
	double GetCurrentGameTime() const;

	/**
	 * Get the current minute of day from the clock subsystem.
	 */
	int32 GetCurrentMinuteOfDay() const;

	/**
	 * Handle hour change from game clock.
	 */
	UFUNCTION()
	void OnHourChanged(int32 NewHour);

	/**
	 * Handle day change from game clock.
	 */
	UFUNCTION()
	void OnDayChanged(int32 NewDay, int32 NewSeason);

	/**
	 * Load NPC definitions from asset manager.
	 */
	void LoadNPCDefinitions();
};
