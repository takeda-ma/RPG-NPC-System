// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameClockTypes.generated.h"

/**
 * Delegate fired when the game minute changes
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMinuteChanged, int32, NewMinute);

/**
 * Delegate fired when the game hour changes
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHourChanged, int32, NewHour);

/**
 * Delegate fired when the game day changes
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDayChanged, int32, NewDay, int32, NewSeason);

/**
 * Delegate fired when the game season changes
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSeasonChanged, int32, NewSeason);

/**
 * Delegate fired when time is paused or resumed
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTimePauseStateChanged, bool, bIsPaused);

/**
 * Enum representing seasons in the game
 */
UENUM(BlueprintType)
enum class EGameSeason : uint8
{
	Spring = 0,
	Summer = 1,
	Fall = 2,
	Winter = 3
};

/**
 * Struct representing a specific point in game time
 */
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FGameDateTime
{
	GENERATED_BODY()

	/** Current year (1-based) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time")
	int32 Year = 1;

	/** Current season (0-3) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time")
	EGameSeason Season = EGameSeason::Spring;

	/** Current day of season (1-based) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time")
	int32 Day = 1;

	/** Current hour (0-23) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time")
	int32 Hour = 6;

	/** Current minute (0-59) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time")
	int32 Minute = 0;

	FGameDateTime() = default;

	FGameDateTime(int32 InYear, EGameSeason InSeason, int32 InDay, int32 InHour, int32 InMinute)
		: Year(InYear), Season(InSeason), Day(InDay), Hour(InHour), Minute(InMinute)
	{
	}

	/** Get total minutes since midnight */
	int32 GetMinuteOfDay() const
	{
		return Hour * 60 + Minute;
	}

	/** Get normalized time of day (0.0 = midnight, 1.0 = next midnight) */
	float GetNormalizedTimeOfDay() const
	{
		return static_cast<float>(GetMinuteOfDay()) / 1440.0f;
	}

	/** Convert to a readable string */
	FString ToString() const
	{
		static const TCHAR* SeasonNames[] = { TEXT("Spring"), TEXT("Summer"), TEXT("Fall"), TEXT("Winter") };
		return FString::Printf(TEXT("Year %d, %s Day %d, %02d:%02d"),
			Year, SeasonNames[static_cast<int32>(Season)], Day, Hour, Minute);
	}

	bool operator==(const FGameDateTime& Other) const
	{
		return Year == Other.Year && Season == Other.Season && Day == Other.Day &&
			   Hour == Other.Hour && Minute == Other.Minute;
	}

	bool operator!=(const FGameDateTime& Other) const
	{
		return !(*this == Other);
	}
};

/**
 * Configuration for the game clock
 */
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FGameClockConfig
{
	GENERATED_BODY()

	/** Game minutes that pass per real-world second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time", meta = (ClampMin = "0.1", ClampMax = "60.0"))
	float TimeScale = 1.0f;

	/** Number of days per season */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time", meta = (ClampMin = "1", ClampMax = "365"))
	int32 DaysPerSeason = 28;

	/** Number of seasons per year */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time", meta = (ClampMin = "1", ClampMax = "12"))
	int32 SeasonsPerYear = 4;

	/** Starting hour when a new day begins (after sleeping) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time", meta = (ClampMin = "0", ClampMax = "23"))
	int32 DayStartHour = 6;

	/** Hour when the day ends (forced sleep/pass out) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time", meta = (ClampMin = "0", ClampMax = "23"))
	int32 DayEndHour = 2;

	FGameClockConfig() = default;
};
