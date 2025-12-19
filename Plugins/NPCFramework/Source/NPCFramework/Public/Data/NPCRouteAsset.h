// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Existence/NPCExistenceTypes.h"
#include "NPCRouteAsset.generated.h"

/**
 * UNPCRouteAsset
 * 
 * Data asset defining a route that NPCs can walk along.
 * Contains waypoints with cumulative distances for efficient position evaluation.
 * 
 * Features:
 * - Waypoint-based routes with automatic distance calculation
 * - Optional wait times at waypoints
 * - Bidirectional traversal support
 * - Efficient distance-based position lookup
 * 
 * Usage:
 * - Create in Content Browser: Right-click -> Miscellaneous -> Data Asset -> NPCRouteAsset
 * - Reference from UNPCScheduleAsset entries
 * - Evaluated by UNPCExistenceSubsystem for WalkRoute segments
 */
UCLASS(BlueprintType)
class NPCFRAMEWORK_API UNPCRouteAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UNPCRouteAsset();

	/** Display name for this route (editor only) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Route")
	FText RouteName;

	/** Description of this route (editor only) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Route", meta = (MultiLine = true))
	FText Description;

	/** Ordered list of waypoints defining the route */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Route")
	TArray<FNPCRouteWaypoint> Waypoints;

	/** Whether this route loops back to the start */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Route")
	bool bIsLoop = false;

	/** Whether NPCs can traverse this route in reverse */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Route")
	bool bAllowReverse = true;

	/** Total length of the route in cm (auto-calculated) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Route")
	float TotalDistance = 0.0f;

	// ==================== Query Methods ====================

	/**
	 * Get the transform at a given distance along the route.
	 * @param Distance - Distance from route start in cm
	 * @param bReverse - Whether traversing in reverse
	 * @return Transform at the specified distance
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Route")
	FTransform GetTransformAtDistance(float Distance, bool bReverse = false) const;

	/**
	 * Get the transform at a normalized position (0-1) along the route.
	 * @param Alpha - Normalized position (0 = start, 1 = end)
	 * @param bReverse - Whether traversing in reverse
	 * @return Transform at the specified position
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Route")
	FTransform GetTransformAtAlpha(float Alpha, bool bReverse = false) const;

	/**
	 * Get the waypoint index and local alpha for a given distance.
	 * @param Distance - Distance from route start in cm
	 * @param OutWaypointIndex - Index of the waypoint before this distance
	 * @param OutLocalAlpha - Interpolation factor to next waypoint (0-1)
	 * @param bReverse - Whether traversing in reverse
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Route")
	void GetWaypointAtDistance(float Distance, int32& OutWaypointIndex, float& OutLocalAlpha, bool bReverse = false) const;

	/**
	 * Get the total time to traverse this route at a given speed.
	 * @param Speed - Movement speed in cm/s
	 * @return Total time in seconds (including wait times)
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Route")
	float GetTotalTraversalTime(float Speed) const;

	/**
	 * Get the distance traveled after a given time at a given speed.
	 * @param Time - Time elapsed in seconds
	 * @param Speed - Movement speed in cm/s
	 * @return Distance traveled in cm
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Route")
	float GetDistanceAtTime(float Time, float Speed) const;

	/**
	 * Get the number of waypoints in this route.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Route")
	int32 GetWaypointCount() const { return Waypoints.Num(); }

	/**
	 * Get a waypoint by index.
	 * @param Index - Waypoint index
	 * @return Waypoint data, or default if invalid index
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Route")
	FNPCRouteWaypoint GetWaypoint(int32 Index) const;

	/**
	 * Check if the route is valid (has at least 2 waypoints).
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Route")
	bool IsValid() const { return Waypoints.Num() >= 2; }

	// ==================== Editor Methods ====================

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	
	/** Recalculate cumulative distances for all waypoints */
	UFUNCTION(CallInEditor, Category = "Route")
	void RecalculateDistances();

	/** Reverse the order of waypoints */
	UFUNCTION(CallInEditor, Category = "Route")
	void ReverseRoute();

	/** Validate the route for common issues */
	UFUNCTION(CallInEditor, Category = "Validation")
	void ValidateRoute();
#endif

protected:
	/**
	 * Internal method to recalculate distances.
	 */
	void RecalculateDistancesInternal();

	/**
	 * Interpolate between two waypoints.
	 */
	FTransform InterpolateWaypoints(const FNPCRouteWaypoint& A, const FNPCRouteWaypoint& B, float Alpha) const;
};
