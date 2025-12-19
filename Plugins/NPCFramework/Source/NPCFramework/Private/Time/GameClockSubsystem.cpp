// Copyright Epic Games, Inc. All Rights Reserved.

#include "Time/GameClockSubsystem.h"
#include "Settings/NPCFrameworkSettings.h"

DECLARE_LOG_CATEGORY_EXTERN(LogNPCGameClock, Log, All);
DEFINE_LOG_CATEGORY(LogNPCGameClock);

UGameClockSubsystem::UGameClockSubsystem()
{
	// Default configuration will be loaded from settings in Initialize()
}

// ==================== UWorldSubsystem Interface ====================

void UGameClockSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Load configuration from settings
	LoadConfigFromSettings();

	UE_LOG(LogNPCGameClock, Log, TEXT("GameClockSubsystem initialized. Starting at %s, TimeScale: %.2f"),
		*CurrentDateTime.ToString(), Config.TimeScale);
}

void UGameClockSubsystem::Deinitialize()
{
	// Clear all delegates
	OnMinuteChangedDelegate.Clear();
	OnHourChangedDelegate.Clear();
	OnDayChangedDelegate.Clear();
	OnSeasonChangedDelegate.Clear();
	OnTimeSkippedDelegate.Clear();
	OnTimePauseStateChangedDelegate.Clear();

	PauseReasons.Empty();

	UE_LOG(LogNPCGameClock, Log, TEXT("GameClockSubsystem deinitialized."));

	Super::Deinitialize();
}

bool UGameClockSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	// Only create if using built-in game clock
	const UNPCFrameworkSettings* Settings = UNPCFrameworkSettings::Get();
	if (Settings && !Settings->bUseBuiltInGameClock)
	{
		UE_LOG(LogNPCGameClock, Log, TEXT("GameClockSubsystem not created - using custom time source."));
		return false;
	}

	return Super::ShouldCreateSubsystem(Outer);
}

// ==================== FTickableGameObject Interface ====================

void UGameClockSubsystem::Tick(float DeltaTime)
{
	if (bIsPaused)
	{
		return;
	}

	// Accumulate time based on time scale
	// TimeScale = game minutes per real second
	AccumulatedMinutes += DeltaTime * Config.TimeScale;

	// Also track total game time in seconds
	// Convert: if TimeScale game minutes pass per real second,
	// then TimeScale * 60 game seconds pass per real second
	TotalGameTimeSeconds += DeltaTime * Config.TimeScale * 60.0;

	// Process whole minutes
	while (AccumulatedMinutes >= 1.0f)
	{
		AccumulatedMinutes -= 1.0f;
		AdvanceOneMinute();
	}
}

TStatId UGameClockSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGameClockSubsystem, STATGROUP_Tickables);
}

bool UGameClockSubsystem::IsTickable() const
{
	// Only tick if we have a valid world and are not paused
	return GetWorld() != nullptr && !bIsPaused;
}

ETickableTickType UGameClockSubsystem::GetTickableTickType() const
{
	return ETickableTickType::Conditional;
}

// ==================== INPCTimeSource Interface ====================

double UGameClockSubsystem::GetGameTimeSeconds() const
{
	return TotalGameTimeSeconds;
}

float UGameClockSubsystem::GetTimeOfDayNormalized() const
{
	return CurrentDateTime.GetNormalizedTimeOfDay();
}

int32 UGameClockSubsystem::GetCurrentMinute() const
{
	return CurrentDateTime.GetMinuteOfDay();
}

int32 UGameClockSubsystem::GetCurrentHour() const
{
	return CurrentDateTime.Hour;
}

int32 UGameClockSubsystem::GetCurrentDay() const
{
	return CurrentDateTime.Day;
}

int32 UGameClockSubsystem::GetCurrentSeason() const
{
	return static_cast<int32>(CurrentDateTime.Season);
}

int32 UGameClockSubsystem::GetCurrentYear() const
{
	return CurrentDateTime.Year;
}

FGameDateTime UGameClockSubsystem::GetCurrentDateTime() const
{
	return CurrentDateTime;
}

bool UGameClockSubsystem::IsPaused() const
{
	return bIsPaused;
}

float UGameClockSubsystem::GetTimeScale() const
{
	return Config.TimeScale;
}

FOnMinuteChanged& UGameClockSubsystem::OnMinuteChanged()
{
	return OnMinuteChangedDelegate;
}

FOnHourChanged& UGameClockSubsystem::OnHourChanged()
{
	return OnHourChangedDelegate;
}

FOnDayChanged& UGameClockSubsystem::OnDayChanged()
{
	return OnDayChangedDelegate;
}

FOnSeasonChanged& UGameClockSubsystem::OnSeasonChanged()
{
	return OnSeasonChangedDelegate;
}

// ==================== Time Control ====================

void UGameClockSubsystem::PauseTime(FName Reason)
{
	if (Reason.IsNone())
	{
		UE_LOG(LogNPCGameClock, Warning, TEXT("PauseTime called with empty reason - ignoring."));
		return;
	}

	bool bWasAlreadyPresent = false;
	PauseReasons.Add(Reason, &bWasAlreadyPresent);

	if (!bWasAlreadyPresent)
	{
		UE_LOG(LogNPCGameClock, Verbose, TEXT("Time paused. Reason: %s (Total reasons: %d)"),
			*Reason.ToString(), PauseReasons.Num());
		UpdatePauseState();
	}
}

void UGameClockSubsystem::ResumeTime(FName Reason)
{
	if (Reason.IsNone())
	{
		UE_LOG(LogNPCGameClock, Warning, TEXT("ResumeTime called with empty reason - ignoring."));
		return;
	}

	int32 NumRemoved = PauseReasons.Remove(Reason);

	if (NumRemoved > 0)
	{
		UE_LOG(LogNPCGameClock, Verbose, TEXT("Pause reason removed: %s (Remaining reasons: %d)"),
			*Reason.ToString(), PauseReasons.Num());
		UpdatePauseState();
	}
}

void UGameClockSubsystem::ForceResumeTime()
{
	if (PauseReasons.Num() > 0)
	{
		UE_LOG(LogNPCGameClock, Warning, TEXT("ForceResumeTime called - clearing %d pause reasons."),
			PauseReasons.Num());
		PauseReasons.Empty();
		UpdatePauseState();
	}
}

void UGameClockSubsystem::AdvanceTime(int32 Minutes)
{
	if (Minutes <= 0)
	{
		return;
	}

	const int32 StartDay = CurrentDateTime.Day;

	// Advance minute by minute to fire all events properly
	for (int32 i = 0; i < Minutes; ++i)
	{
		AdvanceOneMinute();
	}

	// Fire time skipped event
	const bool bDayChanged = (CurrentDateTime.Day != StartDay);
	OnTimeSkippedDelegate.Broadcast(Minutes, bDayChanged);

	UE_LOG(LogNPCGameClock, Log, TEXT("Time advanced by %d minutes. Now: %s"),
		Minutes, *CurrentDateTime.ToString());
}

void UGameClockSubsystem::SkipToTime(int32 TargetMinute)
{
	TargetMinute = FMath::Clamp(TargetMinute, 0, 1439);

	const int32 CurrentMinuteOfDay = CurrentDateTime.GetMinuteOfDay();
	int32 MinutesToAdvance;

	if (TargetMinute > CurrentMinuteOfDay)
	{
		// Target is later today
		MinutesToAdvance = TargetMinute - CurrentMinuteOfDay;
	}
	else
	{
		// Target is tomorrow (or same time = full day)
		MinutesToAdvance = (1440 - CurrentMinuteOfDay) + TargetMinute;
	}

	if (MinutesToAdvance > 0)
	{
		AdvanceTime(MinutesToAdvance);
	}
}

void UGameClockSubsystem::SkipToNextDay()
{
	// Skip to DayStartHour of the next day
	const int32 TargetMinute = Config.DayStartHour * 60;
	const int32 CurrentMinuteOfDay = CurrentDateTime.GetMinuteOfDay();

	// Calculate minutes to next day's start
	int32 MinutesToAdvance = (1440 - CurrentMinuteOfDay) + TargetMinute;

	if (MinutesToAdvance > 0)
	{
		AdvanceTime(MinutesToAdvance);
	}
}

void UGameClockSubsystem::SetTimeScale(float NewScale)
{
	Config.TimeScale = FMath::Max(0.0f, NewScale);

	UE_LOG(LogNPCGameClock, Log, TEXT("Time scale set to: %.2f"), Config.TimeScale);
}

void UGameClockSubsystem::SetDateTime(const FGameDateTime& NewDateTime)
{
	CurrentDateTime = NewDateTime;

	// Recalculate total game time based on new date
	// This is an approximation - assumes 1440 minutes per day
	const int32 TotalDays = (CurrentDateTime.Year - 1) * Config.SeasonsPerYear * Config.DaysPerSeason
		+ static_cast<int32>(CurrentDateTime.Season) * Config.DaysPerSeason
		+ (CurrentDateTime.Day - 1);
	const int32 TotalMinutes = TotalDays * 1440 + CurrentDateTime.GetMinuteOfDay();
	TotalGameTimeSeconds = TotalMinutes * 60.0;

	UE_LOG(LogNPCGameClock, Log, TEXT("DateTime set directly to: %s"), *CurrentDateTime.ToString());
}

// ==================== Configuration ====================

void UGameClockSubsystem::SetConfig(const FGameClockConfig& NewConfig)
{
	Config = NewConfig;

	UE_LOG(LogNPCGameClock, Log, TEXT("Clock configuration updated. TimeScale: %.2f, DaysPerSeason: %d"),
		Config.TimeScale, Config.DaysPerSeason);
}

// ==================== Query Helpers ====================

bool UGameClockSubsystem::IsDaytime() const
{
	const int32 CurrentHour = CurrentDateTime.Hour;

	// Handle wrap-around (e.g., DayStartHour=6, DayEndHour=2)
	if (Config.DayStartHour < Config.DayEndHour)
	{
		// Simple case: day is between start and end
		return CurrentHour >= Config.DayStartHour && CurrentHour < Config.DayEndHour;
	}
	else
	{
		// Wrap-around case: day is from start to midnight, then midnight to end
		return CurrentHour >= Config.DayStartHour || CurrentHour < Config.DayEndHour;
	}
}

bool UGameClockSubsystem::IsNighttime() const
{
	return !IsDaytime();
}

// ==================== Save/Load ====================

void UGameClockSubsystem::GetStateForSave(FGameDateTime& OutDateTime, double& OutTotalGameTime) const
{
	OutDateTime = CurrentDateTime;
	OutTotalGameTime = TotalGameTimeSeconds;
}

void UGameClockSubsystem::LoadStateFromSave(const FGameDateTime& InDateTime, double InTotalGameTime)
{
	CurrentDateTime = InDateTime;
	TotalGameTimeSeconds = InTotalGameTime;
	AccumulatedMinutes = 0.0f;

	UE_LOG(LogNPCGameClock, Log, TEXT("State loaded from save. DateTime: %s, TotalGameTime: %.2f"),
		*CurrentDateTime.ToString(), TotalGameTimeSeconds);
}

// ==================== Internal Methods ====================

void UGameClockSubsystem::AdvanceOneMinute()
{
	const int32 OldHour = CurrentDateTime.Hour;
	const int32 OldDay = CurrentDateTime.Day;
	const EGameSeason OldSeason = CurrentDateTime.Season;

	// Advance minute
	CurrentDateTime.Minute++;

	// Handle minute overflow -> hour change
	if (CurrentDateTime.Minute >= 60)
	{
		CurrentDateTime.Minute = 0;
		CurrentDateTime.Hour++;

		// Handle hour overflow -> day change
		if (CurrentDateTime.Hour >= 24)
		{
			CurrentDateTime.Hour = 0;
			CurrentDateTime.Day++;

			// Handle day overflow -> season change
			if (CurrentDateTime.Day > Config.DaysPerSeason)
			{
				CurrentDateTime.Day = 1;
				int32 SeasonIndex = static_cast<int32>(CurrentDateTime.Season) + 1;

				// Handle season overflow -> year change
				if (SeasonIndex >= Config.SeasonsPerYear)
				{
					SeasonIndex = 0;
					CurrentDateTime.Year++;
				}

				CurrentDateTime.Season = static_cast<EGameSeason>(SeasonIndex);
			}
		}
	}

	// Broadcast events in order: minute, hour, day, season
	BroadcastMinuteBoundary();

	if (CurrentDateTime.Hour != OldHour)
	{
		BroadcastHourBoundary();
	}

	if (CurrentDateTime.Day != OldDay)
	{
		BroadcastDayBoundary();
	}

	if (CurrentDateTime.Season != OldSeason)
	{
		BroadcastSeasonBoundary();
	}
}

void UGameClockSubsystem::BroadcastMinuteBoundary()
{
	const int32 MinuteOfDay = CurrentDateTime.GetMinuteOfDay();
	OnMinuteChangedDelegate.Broadcast(MinuteOfDay);
}

void UGameClockSubsystem::BroadcastHourBoundary()
{
	OnHourChangedDelegate.Broadcast(CurrentDateTime.Hour);

	const UNPCFrameworkSettings* Settings = UNPCFrameworkSettings::Get();
	if (Settings && Settings->bEnableDebugLogging)
	{
		UE_LOG(LogNPCGameClock, Log, TEXT("Hour changed: %02d:00"), CurrentDateTime.Hour);
	}
}

void UGameClockSubsystem::BroadcastDayBoundary()
{
	OnDayChangedDelegate.Broadcast(CurrentDateTime.Day, static_cast<int32>(CurrentDateTime.Season));

	UE_LOG(LogNPCGameClock, Log, TEXT("Day changed: %s"), *CurrentDateTime.ToString());
}

void UGameClockSubsystem::BroadcastSeasonBoundary()
{
	OnSeasonChangedDelegate.Broadcast(static_cast<int32>(CurrentDateTime.Season));

	static const TCHAR* SeasonNames[] = { TEXT("Spring"), TEXT("Summer"), TEXT("Fall"), TEXT("Winter") };
	UE_LOG(LogNPCGameClock, Log, TEXT("Season changed: %s, Year %d"),
		SeasonNames[static_cast<int32>(CurrentDateTime.Season)], CurrentDateTime.Year);
}

void UGameClockSubsystem::UpdatePauseState()
{
	const bool bNewPauseState = PauseReasons.Num() > 0;

	if (bNewPauseState != bIsPaused)
	{
		bIsPaused = bNewPauseState;
		OnTimePauseStateChangedDelegate.Broadcast(bIsPaused);

		UE_LOG(LogNPCGameClock, Log, TEXT("Time %s"), bIsPaused ? TEXT("PAUSED") : TEXT("RESUMED"));
	}
}

void UGameClockSubsystem::LoadConfigFromSettings()
{
	const UNPCFrameworkSettings* Settings = UNPCFrameworkSettings::Get();

	if (Settings)
	{
		Config = Settings->DefaultClockConfig;
		CurrentDateTime = Settings->StartingDateTime;
	}
	else
	{
		// Fallback defaults
		Config.TimeScale = 1.0f;
		Config.DaysPerSeason = 28;
		Config.SeasonsPerYear = 4;
		Config.DayStartHour = 6;
		Config.DayEndHour = 2;

		CurrentDateTime.Year = 1;
		CurrentDateTime.Season = EGameSeason::Spring;
		CurrentDateTime.Day = 1;
		CurrentDateTime.Hour = 6;
		CurrentDateTime.Minute = 0;
	}

	// Initialize total game time based on starting date
	const int32 TotalDays = (CurrentDateTime.Year - 1) * Config.SeasonsPerYear * Config.DaysPerSeason
		+ static_cast<int32>(CurrentDateTime.Season) * Config.DaysPerSeason
		+ (CurrentDateTime.Day - 1);
	const int32 TotalMinutes = TotalDays * 1440 + CurrentDateTime.GetMinuteOfDay();
	TotalGameTimeSeconds = TotalMinutes * 60.0;

	AccumulatedMinutes = 0.0f;
	bIsPaused = false;
}
