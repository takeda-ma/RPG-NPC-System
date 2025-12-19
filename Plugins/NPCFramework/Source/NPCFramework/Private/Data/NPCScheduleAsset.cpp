// Copyright Epic Games, Inc. All Rights Reserved.

#include "Data/NPCScheduleAsset.h"
#include "Data/NPCRouteAsset.h"

UNPCScheduleAsset::UNPCScheduleAsset()
{
	ScheduleName = FText::FromString(TEXT("Default Schedule"));
}

bool UNPCScheduleAsset::FindEntryAtTime(
	int32 MinuteOfDay,
	const FGameplayTagContainer& CurrentTags,
	int32 Season,
	int32 DayOfWeek,
	FNPCScheduleEntry& OutEntry) const
{
	const FNPCScheduleEntry* Found = FindEntryAtTimeInternal(MinuteOfDay, CurrentTags, Season, DayOfWeek);
	if (Found)
	{
		OutEntry = *Found;
		return true;
	}
	return false;
}

const FNPCScheduleEntry* UNPCScheduleAsset::FindEntryAtTimeInternal(
	int32 MinuteOfDay,
	const FGameplayTagContainer& CurrentTags,
	int32 Season,
	int32 DayOfWeek) const
{
	const FNPCScheduleEntry* BestEntry = nullptr;
	int32 BestPriority = INT_MIN;

	for (const FNPCScheduleEntry& Entry : Entries)
	{
		// Check if time falls within this entry
		if (!Entry.ContainsMinute(MinuteOfDay))
		{
			continue;
		}

		// Check if conditions are met
		if (!AreConditionsMet(Entry, CurrentTags, Season, DayOfWeek))
		{
			continue;
		}

		// Check priority
		if (Entry.Priority > BestPriority)
		{
			BestEntry = &Entry;
			BestPriority = Entry.Priority;
		}
	}

	return BestEntry;
}

FNPCPlan UNPCScheduleAsset::BuildDailyPlan(
	const FGameplayTagContainer& CurrentTags,
	int32 Season,
	int32 DayOfWeek) const
{
	FNPCPlan Plan;

	// Get all valid entries for today
	TArray<FNPCScheduleEntry> ValidEntries = GetValidEntries(CurrentTags, Season, DayOfWeek);

	// Sort by start time, then by priority (descending)
	ValidEntries.Sort([](const FNPCScheduleEntry& A, const FNPCScheduleEntry& B)
	{
		if (A.StartTimeOfDay != B.StartTimeOfDay)
		{
			return A.StartTimeOfDay < B.StartTimeOfDay;
		}
		return A.Priority > B.Priority;
	});

	// Build segments from entries
	// This is a simplified approach - a more sophisticated version would handle overlaps
	for (const FNPCScheduleEntry& Entry : ValidEntries)
	{
		FNPCPlanSegment Segment;
		Segment.SegmentType = Entry.SegmentType;
		Segment.StartMinute = Entry.StartTimeOfDay;
		Segment.EndMinute = Entry.EndTimeOfDay;
		Segment.AnchorId = Entry.AnchorId;
		Segment.Speed = Entry.Speed;
		Segment.CustomTag = Entry.CustomTag;

		// Set route asset path if applicable
		if (Entry.SegmentType == ENPCSegmentType::WalkRoute && Entry.RouteAsset.IsValid())
		{
			Segment.RouteAssetPath = Entry.RouteAsset.ToSoftObjectPath();
		}

		Plan.Segments.Add(Segment);
	}

	// If no segments, add a default segment covering the whole day
	if (Plan.Segments.Num() == 0)
	{
		FNPCPlanSegment DefaultSegment;
		DefaultSegment.SegmentType = DefaultSegmentType;
		DefaultSegment.StartMinute = 0;
		DefaultSegment.EndMinute = 1440; // Full day
		DefaultSegment.AnchorId = DefaultAnchorId;
		DefaultSegment.Speed = DefaultSpeed;
		Plan.Segments.Add(DefaultSegment);
	}

	return Plan;
}

TArray<FNPCScheduleEntry> UNPCScheduleAsset::GetValidEntries(
	const FGameplayTagContainer& CurrentTags,
	int32 Season,
	int32 DayOfWeek) const
{
	TArray<FNPCScheduleEntry> ValidEntries;

	for (const FNPCScheduleEntry& Entry : Entries)
	{
		if (AreConditionsMet(Entry, CurrentTags, Season, DayOfWeek))
		{
			ValidEntries.Add(Entry);
		}
	}

	return ValidEntries;
}

bool UNPCScheduleAsset::AreConditionsMet(
	const FNPCScheduleEntry& Entry,
	const FGameplayTagContainer& CurrentTags,
	int32 Season,
	int32 DayOfWeek) const
{
	// Check required tags
	if (Entry.RequiredTags.Num() > 0)
	{
		if (!CurrentTags.HasAll(Entry.RequiredTags))
		{
			return false;
		}
	}

	// Check blocking tags
	if (Entry.BlockingTags.Num() > 0)
	{
		if (CurrentTags.HasAny(Entry.BlockingTags))
		{
			return false;
		}
	}

	// Check valid seasons
	if (Entry.ValidSeasons.Num() > 0)
	{
		if (!Entry.ValidSeasons.Contains(Season))
		{
			return false;
		}
	}

	// Check valid days of week
	if (Entry.ValidDaysOfWeek.Num() > 0)
	{
		if (!Entry.ValidDaysOfWeek.Contains(DayOfWeek))
		{
			return false;
		}
	}

	return true;
}

#if WITH_EDITOR
void UNPCScheduleAsset::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	// Auto-validate on property change
	// ValidateSchedule();
}

void UNPCScheduleAsset::ValidateSchedule()
{
	TArray<FString> Warnings;
	TArray<FString> Errors;

	// Check for empty schedule
	if (Entries.Num() == 0)
	{
		Warnings.Add(TEXT("Schedule has no entries. Default behavior will be used."));
	}

	// Check for time gaps and overlaps
	for (int32 i = 0; i < Entries.Num(); ++i)
	{
		const FNPCScheduleEntry& Entry = Entries[i];

		// Check for invalid time ranges
		if (Entry.StartTimeOfDay == Entry.EndTimeOfDay)
		{
			Errors.Add(FString::Printf(TEXT("Entry %d (%s): Start and end time are the same."),
				i, *Entry.DisplayName.ToString()));
		}

		// Check for missing anchor on location-based segments
		if (Entry.SegmentType != ENPCSegmentType::WalkRoute && Entry.AnchorId.IsNone())
		{
			Warnings.Add(FString::Printf(TEXT("Entry %d (%s): No anchor ID specified for %s segment."),
				i, *Entry.DisplayName.ToString(),
				*UEnum::GetValueAsString(Entry.SegmentType)));
		}

		// Check for missing route on walk segments
		if (Entry.SegmentType == ENPCSegmentType::WalkRoute && !Entry.RouteAsset.IsValid())
		{
			Errors.Add(FString::Printf(TEXT("Entry %d (%s): No route asset specified for WalkRoute segment."),
				i, *Entry.DisplayName.ToString()));
		}

		// Check for overlapping entries with same priority
		for (int32 j = i + 1; j < Entries.Num(); ++j)
		{
			const FNPCScheduleEntry& OtherEntry = Entries[j];

			// Simple overlap check (doesn't handle midnight wrap correctly)
			bool bOverlaps = false;
			if (Entry.EndTimeOfDay > Entry.StartTimeOfDay && OtherEntry.EndTimeOfDay > OtherEntry.StartTimeOfDay)
			{
				bOverlaps = !(Entry.EndTimeOfDay <= OtherEntry.StartTimeOfDay || 
							  OtherEntry.EndTimeOfDay <= Entry.StartTimeOfDay);
			}

			if (bOverlaps && Entry.Priority == OtherEntry.Priority)
			{
				Warnings.Add(FString::Printf(TEXT("Entries %d (%s) and %d (%s) overlap with same priority."),
					i, *Entry.DisplayName.ToString(),
					j, *OtherEntry.DisplayName.ToString()));
			}
		}
	}

	// Log results
	for (const FString& Warning : Warnings)
	{
		UE_LOG(LogTemp, Warning, TEXT("Schedule Validation [%s]: %s"), *GetName(), *Warning);
	}

	for (const FString& Error : Errors)
	{
		UE_LOG(LogTemp, Error, TEXT("Schedule Validation [%s]: %s"), *GetName(), *Error);
	}

	if (Warnings.Num() == 0 && Errors.Num() == 0)
	{
		UE_LOG(LogTemp, Log, TEXT("Schedule Validation [%s]: No issues found."), *GetName());
	}
}
#endif
