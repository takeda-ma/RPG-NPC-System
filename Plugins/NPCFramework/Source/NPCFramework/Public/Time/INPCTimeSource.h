// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Time/GameClockTypes.h"
#include "INPCTimeSource.generated.h"

/**
 * Interface for time providers in the NPC Framework.
 * 
 * Implement this interface to provide your own time system to the NPC Framework,
 * or use the built-in UGameClockSubsystem which implements this interface.
 * 
 * The NPC Framework uses this interface to:
 * - Evaluate NPC positions based on schedules
 * - Determine schedule transitions
 * - Drive event-based updates
 * 
 * Example implementation in your game:
 * 
 *   class UMyGameTimeSubsystem : public UWorldSubsystem, public INPCTimeSource
 *   {
 *       // Implement all interface methods...
 *   };
 */
UINTERFACE(MinimalAPI, Blueprintable, meta = (CannotImplementInterfaceInBlueprint))
class UNPCTimeSource : public UInterface
{
	GENERATED_BODY()
};

class NPCFRAMEWORK_API INPCTimeSource
{
	GENERATED_BODY()

public:
	// ==================== Time Queries ====================

	/**
	 * Get the total elapsed game time in seconds since the game started.
	 * This is used for continuous time calculations and interpolation.
	 * 
	 * @return Total game time in seconds
	 */
	virtual double GetGameTimeSeconds() const = 0;

	/**
	 * Get the current time of day as a normalized value (0.0 to 1.0).
	 * 0.0 = midnight, 0.5 = noon, 1.0 = next midnight
	 * 
	 * @return Normalized time of day
	 */
	virtual float GetTimeOfDayNormalized() const = 0;

	/**
	 * Get the current minute of the day (0-1439).
	 * 
	 * @return Current minute (0 = midnight, 720 = noon, 1439 = 11:59 PM)
	 */
	virtual int32 GetCurrentMinute() const = 0;

	/**
	 * Get the current hour (0-23).
	 * 
	 * @return Current hour
	 */
	virtual int32 GetCurrentHour() const = 0;

	/**
	 * Get the current day number.
	 * 
	 * @return Current day (typically 1-based within season)
	 */
	virtual int32 GetCurrentDay() const = 0;

	/**
	 * Get the current season (0-3 for Spring/Summer/Fall/Winter).
	 * 
	 * @return Current season index
	 */
	virtual int32 GetCurrentSeason() const = 0;

	/**
	 * Get the current year.
	 * 
	 * @return Current year (typically 1-based)
	 */
	virtual int32 GetCurrentYear() const = 0;

	/**
	 * Get the full current date/time as a struct.
	 * 
	 * @return Current game date/time
	 */
	virtual FGameDateTime GetCurrentDateTime() const = 0;

	// ==================== Time State ====================

	/**
	 * Check if time is currently paused.
	 * 
	 * @return True if time is paused
	 */
	virtual bool IsPaused() const = 0;

	/**
	 * Get the current time scale (game minutes per real second).
	 * 
	 * @return Current time scale multiplier
	 */
	virtual float GetTimeScale() const = 0;

	// ==================== Events ====================

	/**
	 * Get the delegate that fires when the minute changes.
	 * Subscribe to this for minute-granularity updates.
	 * 
	 * @return Reference to the minute changed delegate
	 */
	virtual FOnMinuteChanged& OnMinuteChanged() = 0;

	/**
	 * Get the delegate that fires when the hour changes.
	 * Subscribe to this for hour-granularity updates (shop hours, etc.).
	 * 
	 * @return Reference to the hour changed delegate
	 */
	virtual FOnHourChanged& OnHourChanged() = 0;

	/**
	 * Get the delegate that fires when the day changes.
	 * Subscribe to this for daily updates (crop growth, mail, etc.).
	 * 
	 * @return Reference to the day changed delegate
	 */
	virtual FOnDayChanged& OnDayChanged() = 0;

	/**
	 * Get the delegate that fires when the season changes.
	 * Subscribe to this for seasonal updates (weather, spawns, etc.).
	 * 
	 * @return Reference to the season changed delegate
	 */
	virtual FOnSeasonChanged& OnSeasonChanged() = 0;

	// ==================== Utility ====================

	/**
	 * Convert a minute-of-day value to hour and minute components.
	 * 
	 * @param MinuteOfDay The minute of day (0-1439)
	 * @param OutHour Output hour (0-23)
	 * @param OutMinute Output minute (0-59)
	 */
	static void MinuteOfDayToHourMinute(int32 MinuteOfDay, int32& OutHour, int32& OutMinute)
	{
		OutHour = FMath::Clamp(MinuteOfDay / 60, 0, 23);
		OutMinute = FMath::Clamp(MinuteOfDay % 60, 0, 59);
	}

	/**
	 * Convert hour and minute to minute-of-day.
	 * 
	 * @param Hour The hour (0-23)
	 * @param Minute The minute (0-59)
	 * @return Minute of day (0-1439)
	 */
	static int32 HourMinuteToMinuteOfDay(int32 Hour, int32 Minute)
	{
		return FMath::Clamp(Hour, 0, 23) * 60 + FMath::Clamp(Minute, 0, 59);
	}
};
