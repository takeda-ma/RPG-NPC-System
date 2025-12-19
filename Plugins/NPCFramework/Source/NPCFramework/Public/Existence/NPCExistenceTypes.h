// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NPCExistenceTypes.generated.h"

/**
 * Enum defining the type of schedule segment an NPC can be in.
 */
UENUM(BlueprintType)
enum class ENPCSegmentType : uint8
{
	/** NPC is idle at a specific anchor point */
	IdleAtAnchor UMETA(DisplayName = "Idle at Anchor"),
	
	/** NPC is walking along a route */
	WalkRoute UMETA(DisplayName = "Walk Route"),
	
	/** NPC is working at a location (with optional micro-wander) */
	WorkLoop UMETA(DisplayName = "Work Loop"),
	
	/** NPC is sleeping (typically at home) */
	Sleep UMETA(DisplayName = "Sleep"),
	
	/** NPC is in a shop/service role */
	ShopKeeping UMETA(DisplayName = "Shop Keeping"),
	
	/** Custom segment type for game-specific behaviors */
	Custom UMETA(DisplayName = "Custom")
};

/**
 * Enum defining the existence tier of an NPC (how much detail we track).
 */
UENUM(BlueprintType)
enum class ENPCExistenceTier : uint8
{
	/** Far away - schedule state only, no micro updates */
	E3_Far UMETA(DisplayName = "E3 - Far (Schedule Only)"),
	
	/** Mid distance - analytic position only */
	E2_Mid UMETA(DisplayName = "E2 - Mid (Analytic)"),
	
	/** Near player - analytic + micro-wander updates */
	E1_Near UMETA(DisplayName = "E1 - Near (Micro Updates)"),
	
	/** Immediate - visual actor governs motion */
	E0_Immediate UMETA(DisplayName = "E0 - Immediate (Visual)")
};

/**
 * Enum defining event types for the NPC event scheduler.
 */
UENUM(BlueprintType)
enum class ENPCEventType : uint8
{
	/** Schedule segment boundary reached */
	SegmentBoundary UMETA(DisplayName = "Segment Boundary"),
	
	/** Forced replan due to external change (quest, state) */
	ForcedReplan UMETA(DisplayName = "Forced Replan"),
	
	/** Micro-wander update for near NPCs */
	MicroUpdate UMETA(DisplayName = "Micro Update"),
	
	/** Custom event for game-specific logic */
	Custom UMETA(DisplayName = "Custom")
};

/**
 * A single waypoint in an NPC route.
 */
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCRouteWaypoint
{
	GENERATED_BODY()

	/** World location of this waypoint */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Route")
	FVector Location = FVector::ZeroVector;

	/** Optional rotation at this waypoint (for facing direction) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Route")
	FRotator Rotation = FRotator::ZeroRotator;

	/** Cumulative distance from route start to this waypoint */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Route")
	float CumulativeDistance = 0.0f;

	/** Optional wait time at this waypoint (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Route", meta = (ClampMin = "0.0"))
	float WaitTime = 0.0f;

	/** Optional tag for this waypoint (for scripting) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Route")
	FName WaypointTag;
};

/**
 * A single segment in an NPC's daily plan.
 * Represents what the NPC is doing during a time window.
 */
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCPlanSegment
{
	GENERATED_BODY()

	/** Type of activity during this segment */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Plan")
	ENPCSegmentType SegmentType = ENPCSegmentType::IdleAtAnchor;

	/** Start time in minutes from midnight (0-1439) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Plan", meta = (ClampMin = "0", ClampMax = "1439"))
	int32 StartMinute = 0;

	/** End time in minutes from midnight (0-1439) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Plan", meta = (ClampMin = "0", ClampMax = "1439"))
	int32 EndMinute = 0;

	/** Anchor ID for IdleAtAnchor, WorkLoop, ShopKeeping segments */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Plan")
	FName AnchorId;

	/** Route asset path for WalkRoute segments */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Plan")
	FSoftObjectPath RouteAssetPath;

	/** Movement speed for this segment (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Plan", meta = (ClampMin = "0.0"))
	float Speed = 200.0f;

	/** Custom tag for game-specific logic */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Plan")
	FName CustomTag;

	/** Duration of this segment in minutes */
	int32 GetDurationMinutes() const
	{
		if (EndMinute >= StartMinute)
		{
			return EndMinute - StartMinute;
		}
		// Wraps past midnight
		return (1440 - StartMinute) + EndMinute;
	}

	/** Check if a given minute falls within this segment */
	bool ContainsMinute(int32 Minute) const
	{
		if (EndMinute >= StartMinute)
		{
			return Minute >= StartMinute && Minute < EndMinute;
		}
		// Wraps past midnight
		return Minute >= StartMinute || Minute < EndMinute;
	}
};

/**
 * The complete daily plan for an NPC.
 * Contains all segments that make up a day's schedule.
 */
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCPlan
{
	GENERATED_BODY()

	/** Ordered list of plan segments for the day */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Plan")
	TArray<FNPCPlanSegment> Segments;

	/** Find the segment that contains the given minute of day */
	const FNPCPlanSegment* FindSegmentAtMinute(int32 Minute) const
	{
		for (const FNPCPlanSegment& Segment : Segments)
		{
			if (Segment.ContainsMinute(Minute))
			{
				return &Segment;
			}
		}
		return nullptr;
	}

	/** Find the index of the segment that contains the given minute */
	int32 FindSegmentIndexAtMinute(int32 Minute) const
	{
		for (int32 i = 0; i < Segments.Num(); ++i)
		{
			if (Segments[i].ContainsMinute(Minute))
			{
				return i;
			}
		}
		return INDEX_NONE;
	}
};

/**
 * Runtime record for a single NPC's existence state.
 * This is the authoritative data for where an NPC is and what they're doing.
 */
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCRecord
{
	GENERATED_BODY()

	/** Unique identifier for this NPC */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Record")
	FGuid NPCId;

	/** Optional district/region identifier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Record")
	FName DistrictId;

	/** Last committed transform (only used when demoting from visual tier) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Record")
	FTransform LastCommittedTransform;

	/** Current daily plan */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Record")
	FNPCPlan CurrentPlan;

	/** Current segment index within the plan */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Record")
	int32 SegmentIndex = 0;

	/** Game time (seconds) when the current segment started */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Record")
	double SegmentStartTime = 0.0;

	/** Random seed for deterministic micro-wander */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Record")
	int32 Seed = 0;

	/** State flags for quest stages, availability, etc. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Record")
	TMap<FName, int32> StateFlags;

	/** Cached next event time for heap scheduling */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Record")
	double NextEventTime = 0.0;

	/** Current existence tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Record")
	ENPCExistenceTier ExistenceTier = ENPCExistenceTier::E3_Far;

	/** Whether this NPC is currently active (not despawned/disabled) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Record")
	bool bIsActive = true;

	/** Get a state flag value, returns 0 if not found */
	int32 GetStateFlag(FName FlagName) const
	{
		const int32* Value = StateFlags.Find(FlagName);
		return Value ? *Value : 0;
	}

	/** Set a state flag value */
	void SetStateFlag(FName FlagName, int32 Value)
	{
		StateFlags.Add(FlagName, Value);
	}

	/** Get the current segment, or nullptr if invalid */
	const FNPCPlanSegment* GetCurrentSegment() const
	{
		if (CurrentPlan.Segments.IsValidIndex(SegmentIndex))
		{
			return &CurrentPlan.Segments[SegmentIndex];
		}
		return nullptr;
	}
};

/**
 * Event entry for the NPC event scheduler (min-heap).
 */
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCEvent
{
	GENERATED_BODY()

	/** Game time (seconds) when this event should fire */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Event")
	double Time = 0.0;

	/** NPC this event is for */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Event")
	FGuid NPCId;

	/** Type of event */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Event")
	ENPCEventType EventType = ENPCEventType::SegmentBoundary;

	/** Custom payload for game-specific events */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Event")
	FName CustomPayload;

	/** Comparison operator for heap ordering (min-heap by time) */
	bool operator<(const FNPCEvent& Other) const
	{
		return Time < Other.Time;
	}

	/** Greater-than for heap (we want min-heap, so invert) */
	bool operator>(const FNPCEvent& Other) const
	{
		return Time > Other.Time;
	}
};

/**
 * Predicate for min-heap ordering of NPC events.
 */
struct FNPCEventHeapPredicate
{
	bool operator()(const FNPCEvent& A, const FNPCEvent& B) const
	{
		// Return true if A should be lower in the heap (fired later)
		// Min-heap: smallest time at top
		return A.Time > B.Time;
	}
};

/**
 * Query result for spatial NPC lookups.
 */
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCSpatialQueryResult
{
	GENERATED_BODY()

	/** NPC identifier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Query")
	FGuid NPCId;

	/** Distance from query origin */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Query")
	float Distance = 0.0f;

	/** Evaluated transform at query time */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Query")
	FTransform Transform;
};

/**
 * Configuration for NPC existence tiers.
 */
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCExistenceTierConfig
{
	GENERATED_BODY()

	/** Distance threshold for E3 (far) tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Tiers", meta = (ClampMin = "0.0"))
	float E3_FarDistance = 10000.0f;

	/** Distance threshold for E2 (mid) tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Tiers", meta = (ClampMin = "0.0"))
	float E2_MidDistance = 5000.0f;

	/** Distance threshold for E1 (near) tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Tiers", meta = (ClampMin = "0.0"))
	float E1_NearDistance = 2500.0f;

	/** Hysteresis buffer to prevent tier thrashing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Tiers", meta = (ClampMin = "0.0"))
	float HysteresisBuffer = 200.0f;

	/** Update interval for E1 micro-wander (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Tiers", meta = (ClampMin = "0.1"))
	float E1_MicroUpdateInterval = 5.0f;
};

/**
 * Anchor registration data for the anchor registry.
 */
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCAnchorData
{
	GENERATED_BODY()

	/** Unique identifier for this anchor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Anchor")
	FName AnchorId;

	/** World transform of the anchor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Anchor")
	FTransform Transform;

	/** Optional tags for filtering */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Anchor")
	FGameplayTagContainer AnchorTags;

	/** Whether this anchor is currently valid/active */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Anchor")
	bool bIsValid = true;
};
