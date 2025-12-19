// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Existence/NPCExistenceTypes.h"
#include "NPCScheduleAsset.generated.h"

/**
 * A single entry in an NPC's schedule.
 * Defines what the NPC does during a specific time window.
 */
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCScheduleEntry
{
	GENERATED_BODY()

	/** Display name for this entry (editor only) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule")
	FText DisplayName;

	/** Start time of day in minutes (0-1439, where 0 = midnight, 360 = 6:00 AM) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule", meta = (ClampMin = "0", ClampMax = "1439"))
	int32 StartTimeOfDay = 0;

	/** End time of day in minutes (0-1439) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule", meta = (ClampMin = "0", ClampMax = "1439"))
	int32 EndTimeOfDay = 0;

	/** Type of activity during this time window */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule")
	ENPCSegmentType SegmentType = ENPCSegmentType::IdleAtAnchor;

	/** Anchor ID for location-based segments (IdleAtAnchor, WorkLoop, ShopKeeping) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule", meta = (EditCondition = "SegmentType != ENPCSegmentType::WalkRoute"))
	FName AnchorId;

	/** Route asset for WalkRoute segments */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule", meta = (EditCondition = "SegmentType == ENPCSegmentType::WalkRoute"))
	TSoftObjectPtr<class UNPCRouteAsset> RouteAsset;

	/** Movement speed for this segment (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule", meta = (ClampMin = "0.0"))
	float Speed = 200.0f;

	/** Priority for conflict resolution (higher = more important) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule", meta = (ClampMin = "0"))
	int32 Priority = 0;

	/** Conditions that must be met for this entry to be active */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule|Conditions")
	FGameplayTagContainer RequiredTags;

	/** Tags that prevent this entry from being active */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule|Conditions")
	FGameplayTagContainer BlockingTags;

	/** Specific seasons this entry is valid for (empty = all seasons) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule|Conditions")
	TArray<int32> ValidSeasons;

	/** Specific days of the week this entry is valid for (0-6, empty = all days) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule|Conditions")
	TArray<int32> ValidDaysOfWeek;

	/** Custom tag for game-specific logic */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule")
	FName CustomTag;

	/** Get the duration of this entry in minutes */
	int32 GetDurationMinutes() const
	{
		if (EndTimeOfDay >= StartTimeOfDay)
		{
			return EndTimeOfDay - StartTimeOfDay;
		}
		// Wraps past midnight
		return (1440 - StartTimeOfDay) + EndTimeOfDay;
	}

	/** Check if a given minute falls within this entry's time window */
	bool ContainsMinute(int32 Minute) const
	{
		if (EndTimeOfDay >= StartTimeOfDay)
		{
			return Minute >= StartTimeOfDay && Minute < EndTimeOfDay;
		}
		// Wraps past midnight
		return Minute >= StartTimeOfDay || Minute < EndTimeOfDay;
	}

	/** Get start time as hours and minutes */
	void GetStartTime(int32& OutHour, int32& OutMinute) const
	{
		OutHour = StartTimeOfDay / 60;
		OutMinute = StartTimeOfDay % 60;
	}

	/** Get end time as hours and minutes */
	void GetEndTime(int32& OutHour, int32& OutMinute) const
	{
		OutHour = EndTimeOfDay / 60;
		OutMinute = EndTimeOfDay % 60;
	}
};

/**
 * UNPCScheduleAsset
 * 
 * Data asset defining an NPC's daily schedule.
 * Contains a list of schedule entries that define what the NPC does throughout the day.
 * 
 * Features:
 * - Time-based schedule entries with start/end times
 * - Conditional entries based on tags, seasons, days of week
 * - Priority-based conflict resolution
 * - Support for different segment types (idle, walk, work, shop, sleep)
 * 
 * Usage:
 * - Create in Content Browser: Right-click -> Miscellaneous -> Data Asset -> NPCScheduleAsset
 * - Reference from UNPCDefinition
 * - Evaluated by UNPCExistenceSubsystem to build daily plans
 */
UCLASS(BlueprintType)
class NPCFRAMEWORK_API UNPCScheduleAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UNPCScheduleAsset();

	/** Display name for this schedule (editor only) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule")
	FText ScheduleName;

	/** Description of this schedule (editor only) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule", meta = (MultiLine = true))
	FText Description;

	/** List of schedule entries defining the NPC's daily routine */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule")
	TArray<FNPCScheduleEntry> Entries;

	/** Default anchor ID to use when no schedule entry is active */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule|Defaults")
	FName DefaultAnchorId;

	/** Default segment type when no schedule entry is active */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule|Defaults")
	ENPCSegmentType DefaultSegmentType = ENPCSegmentType::IdleAtAnchor;

	/** Default movement speed (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Schedule|Defaults", meta = (ClampMin = "0.0"))
	float DefaultSpeed = 200.0f;

	// ==================== Query Methods ====================

	/**
	 * Find the best matching schedule entry for a given time and conditions.
	 * @param MinuteOfDay - Current minute of day (0-1439)
	 * @param CurrentTags - Current gameplay tags for condition checking
	 * @param Season - Current season (0-3)
	 * @param DayOfWeek - Current day of week (0-6)
	 * @param OutEntry - The found entry (if any)
	 * @return True if an entry was found
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Schedule")
	bool FindEntryAtTime(
		int32 MinuteOfDay,
		const FGameplayTagContainer& CurrentTags,
		int32 Season,
		int32 DayOfWeek,
		FNPCScheduleEntry& OutEntry) const;

	/**
	 * Internal version that returns a pointer (for C++ use).
	 */
	const FNPCScheduleEntry* FindEntryAtTimeInternal(
		int32 MinuteOfDay,
		const FGameplayTagContainer& CurrentTags,
		int32 Season,
		int32 DayOfWeek) const;

	/**
	 * Build a complete daily plan from this schedule.
	 * @param CurrentTags - Current gameplay tags for condition checking
	 * @param Season - Current season (0-3)
	 * @param DayOfWeek - Current day of week (0-6)
	 * @return Complete plan for the day
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Schedule")
	FNPCPlan BuildDailyPlan(
		const FGameplayTagContainer& CurrentTags,
		int32 Season,
		int32 DayOfWeek) const;

	/**
	 * Get all entries that are valid for the given conditions.
	 * @param CurrentTags - Current gameplay tags for condition checking
	 * @param Season - Current season (0-3)
	 * @param DayOfWeek - Current day of week (0-6)
	 * @return Array of valid entries
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Schedule")
	TArray<FNPCScheduleEntry> GetValidEntries(
		const FGameplayTagContainer& CurrentTags,
		int32 Season,
		int32 DayOfWeek) const;

	// ==================== Validation ====================

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	
	/** Validate the schedule for common issues */
	UFUNCTION(CallInEditor, Category = "Validation")
	void ValidateSchedule();
#endif

protected:
	/**
	 * Check if an entry's conditions are met.
	 */
	bool AreConditionsMet(
		const FNPCScheduleEntry& Entry,
		const FGameplayTagContainer& CurrentTags,
		int32 Season,
		int32 DayOfWeek) const;
};
