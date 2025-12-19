// Copyright Epic Games, Inc. All Rights Reserved.

#include "Data/NPCRouteAsset.h"

UNPCRouteAsset::UNPCRouteAsset()
{
	RouteName = FText::FromString(TEXT("Default Route"));
}

FTransform UNPCRouteAsset::GetTransformAtDistance(float Distance, bool bReverse) const
{
	if (Waypoints.Num() < 2)
	{
		if (Waypoints.Num() == 1)
		{
			return FTransform(Waypoints[0].Rotation, Waypoints[0].Location);
		}
		return FTransform::Identity;
	}

	// Handle reverse traversal
	if (bReverse)
	{
		Distance = TotalDistance - Distance;
	}

	// Clamp distance to valid range
	Distance = FMath::Clamp(Distance, 0.0f, TotalDistance);

	// Handle loop wrapping
	if (bIsLoop && Distance >= TotalDistance)
	{
		Distance = FMath::Fmod(Distance, TotalDistance);
	}

	// Find the segment containing this distance
	int32 WaypointIndex;
	float LocalAlpha;
	GetWaypointAtDistance(Distance, WaypointIndex, LocalAlpha, false);

	// Interpolate between waypoints
	if (WaypointIndex >= 0 && WaypointIndex < Waypoints.Num() - 1)
	{
		return InterpolateWaypoints(Waypoints[WaypointIndex], Waypoints[WaypointIndex + 1], LocalAlpha);
	}
	else if (WaypointIndex >= 0 && WaypointIndex < Waypoints.Num())
	{
		// At or past the last waypoint
		return FTransform(Waypoints[WaypointIndex].Rotation, Waypoints[WaypointIndex].Location);
	}

	return FTransform::Identity;
}

FTransform UNPCRouteAsset::GetTransformAtAlpha(float Alpha, bool bReverse) const
{
	Alpha = FMath::Clamp(Alpha, 0.0f, 1.0f);
	return GetTransformAtDistance(Alpha * TotalDistance, bReverse);
}

void UNPCRouteAsset::GetWaypointAtDistance(float Distance, int32& OutWaypointIndex, float& OutLocalAlpha, bool bReverse) const
{
	OutWaypointIndex = 0;
	OutLocalAlpha = 0.0f;

	if (Waypoints.Num() < 2)
	{
		return;
	}

	// Handle reverse
	if (bReverse)
	{
		Distance = TotalDistance - Distance;
	}

	// Clamp distance
	Distance = FMath::Clamp(Distance, 0.0f, TotalDistance);

	// Binary search for the segment
	for (int32 i = 0; i < Waypoints.Num() - 1; ++i)
	{
		const float SegmentStart = Waypoints[i].CumulativeDistance;
		const float SegmentEnd = Waypoints[i + 1].CumulativeDistance;

		if (Distance >= SegmentStart && Distance <= SegmentEnd)
		{
			OutWaypointIndex = i;
			const float SegmentLength = SegmentEnd - SegmentStart;
			if (SegmentLength > KINDA_SMALL_NUMBER)
			{
				OutLocalAlpha = (Distance - SegmentStart) / SegmentLength;
			}
			else
			{
				OutLocalAlpha = 0.0f;
			}
			return;
		}
	}

	// Past the end
	OutWaypointIndex = Waypoints.Num() - 2;
	OutLocalAlpha = 1.0f;
}

float UNPCRouteAsset::GetTotalTraversalTime(float Speed) const
{
	if (Speed <= KINDA_SMALL_NUMBER || Waypoints.Num() < 2)
	{
		return 0.0f;
	}

	// Time to walk the distance
	float TotalTime = TotalDistance / Speed;

	// Add wait times at each waypoint
	for (const FNPCRouteWaypoint& Waypoint : Waypoints)
	{
		TotalTime += Waypoint.WaitTime;
	}

	return TotalTime;
}

float UNPCRouteAsset::GetDistanceAtTime(float Time, float Speed) const
{
	if (Speed <= KINDA_SMALL_NUMBER || Waypoints.Num() < 2 || Time <= 0.0f)
	{
		return 0.0f;
	}

	float RemainingTime = Time;
	float CurrentDistance = 0.0f;

	for (int32 i = 0; i < Waypoints.Num() - 1; ++i)
	{
		// Handle wait time at current waypoint
		if (Waypoints[i].WaitTime > 0.0f)
		{
			if (RemainingTime <= Waypoints[i].WaitTime)
			{
				// Still waiting at this waypoint
				return CurrentDistance;
			}
			RemainingTime -= Waypoints[i].WaitTime;
		}

		// Calculate segment length
		const float SegmentLength = Waypoints[i + 1].CumulativeDistance - Waypoints[i].CumulativeDistance;
		const float SegmentTime = SegmentLength / Speed;

		if (RemainingTime <= SegmentTime)
		{
			// Within this segment
			return CurrentDistance + (RemainingTime * Speed);
		}

		RemainingTime -= SegmentTime;
		CurrentDistance = Waypoints[i + 1].CumulativeDistance;
	}

	// Handle wait time at last waypoint
	if (Waypoints.Last().WaitTime > 0.0f && RemainingTime > 0.0f)
	{
		// Waiting at last waypoint
		return TotalDistance;
	}

	// Past the end
	return TotalDistance;
}

FNPCRouteWaypoint UNPCRouteAsset::GetWaypoint(int32 Index) const
{
	if (Waypoints.IsValidIndex(Index))
	{
		return Waypoints[Index];
	}
	return FNPCRouteWaypoint();
}

FTransform UNPCRouteAsset::InterpolateWaypoints(const FNPCRouteWaypoint& A, const FNPCRouteWaypoint& B, float Alpha) const
{
	// Interpolate location
	const FVector Location = FMath::Lerp(A.Location, B.Location, Alpha);

	// Interpolate rotation (use shortest path)
	const FQuat RotA = A.Rotation.Quaternion();
	const FQuat RotB = B.Rotation.Quaternion();
	const FQuat Rotation = FQuat::Slerp(RotA, RotB, Alpha);

	return FTransform(Rotation, Location);
}

void UNPCRouteAsset::RecalculateDistancesInternal()
{
	TotalDistance = 0.0f;

	if (Waypoints.Num() == 0)
	{
		return;
	}

	// First waypoint is at distance 0
	Waypoints[0].CumulativeDistance = 0.0f;

	// Calculate cumulative distances
	for (int32 i = 1; i < Waypoints.Num(); ++i)
	{
		const float SegmentLength = FVector::Dist(Waypoints[i - 1].Location, Waypoints[i].Location);
		Waypoints[i].CumulativeDistance = Waypoints[i - 1].CumulativeDistance + SegmentLength;
	}

	// Set total distance
	if (Waypoints.Num() > 0)
	{
		TotalDistance = Waypoints.Last().CumulativeDistance;
	}

	// If loop, add distance from last to first
	if (bIsLoop && Waypoints.Num() > 1)
	{
		TotalDistance += FVector::Dist(Waypoints.Last().Location, Waypoints[0].Location);
	}
}

#if WITH_EDITOR
void UNPCRouteAsset::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	// Recalculate distances when waypoints change
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UNPCRouteAsset, Waypoints) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(UNPCRouteAsset, bIsLoop) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(FNPCRouteWaypoint, Location))
	{
		RecalculateDistancesInternal();
	}
}

void UNPCRouteAsset::RecalculateDistances()
{
	RecalculateDistancesInternal();
	MarkPackageDirty();
	UE_LOG(LogTemp, Log, TEXT("Route [%s]: Recalculated distances. Total: %.2f cm"), *GetName(), TotalDistance);
}

void UNPCRouteAsset::ReverseRoute()
{
	if (Waypoints.Num() < 2)
	{
		return;
	}

	Algo::Reverse(Waypoints);
	RecalculateDistancesInternal();
	MarkPackageDirty();
	UE_LOG(LogTemp, Log, TEXT("Route [%s]: Reversed waypoint order."), *GetName());
}

void UNPCRouteAsset::ValidateRoute()
{
	TArray<FString> Warnings;
	TArray<FString> Errors;

	// Check for minimum waypoints
	if (Waypoints.Num() < 2)
	{
		Errors.Add(TEXT("Route must have at least 2 waypoints."));
	}

	// Check for duplicate locations
	for (int32 i = 0; i < Waypoints.Num(); ++i)
	{
		for (int32 j = i + 1; j < Waypoints.Num(); ++j)
		{
			if (FVector::DistSquared(Waypoints[i].Location, Waypoints[j].Location) < 1.0f)
			{
				Warnings.Add(FString::Printf(TEXT("Waypoints %d and %d have nearly identical locations."), i, j));
			}
		}
	}

	// Check for very short segments
	for (int32 i = 0; i < Waypoints.Num() - 1; ++i)
	{
		const float SegmentLength = FVector::Dist(Waypoints[i].Location, Waypoints[i + 1].Location);
		if (SegmentLength < 10.0f)
		{
			Warnings.Add(FString::Printf(TEXT("Segment %d-%d is very short (%.2f cm)."), i, i + 1, SegmentLength));
		}
	}

	// Check for very long wait times
	for (int32 i = 0; i < Waypoints.Num(); ++i)
	{
		if (Waypoints[i].WaitTime > 60.0f)
		{
			Warnings.Add(FString::Printf(TEXT("Waypoint %d has a very long wait time (%.2f seconds)."), i, Waypoints[i].WaitTime));
		}
	}

	// Log results
	for (const FString& Warning : Warnings)
	{
		UE_LOG(LogTemp, Warning, TEXT("Route Validation [%s]: %s"), *GetName(), *Warning);
	}

	for (const FString& Error : Errors)
	{
		UE_LOG(LogTemp, Error, TEXT("Route Validation [%s]: %s"), *GetName(), *Error);
	}

	if (Warnings.Num() == 0 && Errors.Num() == 0)
	{
		UE_LOG(LogTemp, Log, TEXT("Route Validation [%s]: No issues found. Total distance: %.2f cm"), *GetName(), TotalDistance);
	}
}
#endif
