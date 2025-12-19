// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Tickable.h"
#include "Time/INPCTimeSource.h"
#include "Time/GameClockTypes.h"
#include "GameClockSubsystem.generated.h"

/**
 * Delegate fired when time is skipped (sleep, fast travel, etc.)
 * @param MinutesSkipped - Number of minutes that were skipped
 * @param bDayChanged - Whether the skip crossed a day boundary
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTimeSkipped, int32, MinutesSkipped, bool, bDayChanged);

/**
 * UGameClockSubsystem
 * 
 * Default implementation of INPCTimeSource providing Stardew Valley / Harvest Moon style
 * time management for the NPC Framework.
 * 
 * Features:
 * - Configurable time scale (game minutes per real second)
 * - Minute-stepped time advancement with event broadcasting
 * - Pause/resume with reason tracking (multiple systems can pause independently)
 * - Time skipping (sleep, fast travel)
 * - Day/Season/Year progression
 * - Save/Load support
 * 
 * Usage:
 *   UGameClockSubsystem* Clock = GetWorld()->GetSubsystem<UGameClockSubsystem>();
 *   Clock->OnHourChanged().AddUObject(this, &AMyActor::HandleHourChanged);
 *   Clock->PauseTime(TEXT("Dialogue"));
 *   Clock->ResumeTime(TEXT("Dialogue"));
 */
UCLASS()
class NPCFRAMEWORK_API UGameClockSubsystem : public UWorldSubsystem, public FTickableGameObject, public INPCTimeSource
{
	GENERATED_BODY()

public:
	UGameClockSubsystem();

	// ==================== UWorldSubsystem Interface ====================

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	// ==================== FTickableGameObject Interface ====================

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override;
	virtual bool IsTickableInEditor() const override { return false; }
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }

	// ==================== INPCTimeSource Interface ====================

	virtual double GetGameTimeSeconds() const override;
	virtual float GetTimeOfDayNormalized() const override;
	virtual int32 GetCurrentMinute() const override;
	virtual int32 GetCurrentHour() const override;
	virtual int32 GetCurrentDay() const override;
	virtual int32 GetCurrentSeason() const override;
	virtual int32 GetCurrentYear() const override;
	virtual FGameDateTime GetCurrentDateTime() const override;
	virtual bool IsPaused() const override;
	virtual float GetTimeScale() const override;
	virtual FOnMinuteChanged& OnMinuteChanged() override;
	virtual FOnHourChanged& OnHourChanged() override;
	virtual FOnDayChanged& OnDayChanged() override;
	virtual FOnSeasonChanged& OnSeasonChanged() override;

	// ==================== Time Control ====================

	/**
	 * Pause time with a reason tag.
	 * Multiple systems can pause independently - time only resumes when all reasons are removed.
	 * @param Reason - Identifier for the pause reason (e.g., "Dialogue", "Menu", "Cutscene")
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time")
	void PauseTime(FName Reason);

	/**
	 * Resume time by removing a pause reason.
	 * Time only resumes when all pause reasons have been removed.
	 * @param Reason - The pause reason to remove
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time")
	void ResumeTime(FName Reason);

	/**
	 * Force clear all pause reasons and resume time.
	 * Use with caution - may break systems expecting their pause to persist.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time")
	void ForceResumeTime();

	/**
	 * Advance time by a number of minutes.
	 * Fires all appropriate boundary events (minute, hour, day, season).
	 * @param Minutes - Number of minutes to advance
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time")
	void AdvanceTime(int32 Minutes);

	/**
	 * Skip to a specific time of day.
	 * If the target time is earlier than current, advances to that time the next day.
	 * @param TargetMinute - Target minute of day (0-1439)
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time")
	void SkipToTime(int32 TargetMinute);

	/**
	 * Skip to the start of the next day (typically 6:00 AM).
	 * Used for sleeping mechanics.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time")
	void SkipToNextDay();

	/**
	 * Set the time scale (game minutes per real second).
	 * @param NewScale - New time scale value
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time")
	void SetTimeScale(float NewScale);

	/**
	 * Set the current date/time directly.
	 * Use with caution - does not fire intermediate events.
	 * @param NewDateTime - The new date/time to set
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time")
	void SetDateTime(const FGameDateTime& NewDateTime);

	// ==================== Configuration ====================

	/**
	 * Get the current clock configuration.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time")
	const FGameClockConfig& GetConfig() const { return Config; }

	/**
	 * Set the clock configuration.
	 * @param NewConfig - New configuration to apply
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time")
	void SetConfig(const FGameClockConfig& NewConfig);

	// ==================== Query Helpers ====================

	/**
	 * Check if it's currently daytime (between DayStartHour and DayEndHour).
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time")
	bool IsDaytime() const;

	/**
	 * Check if it's currently nighttime.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time")
	bool IsNighttime() const;

	/**
	 * Get the number of active pause reasons.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time")
	int32 GetPauseReasonCount() const { return PauseReasons.Num(); }

	/**
	 * Check if a specific pause reason is active.
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time")
	bool HasPauseReason(FName Reason) const { return PauseReasons.Contains(Reason); }

	// ==================== Save/Load ====================

	/**
	 * Get the current state for saving.
	 * @param OutDateTime - Current date/time
	 * @param OutTotalGameTime - Total elapsed game time in seconds
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time|Save")
	void GetStateForSave(FGameDateTime& OutDateTime, double& OutTotalGameTime) const;

	/**
	 * Restore state from save data.
	 * @param InDateTime - Date/time to restore
	 * @param InTotalGameTime - Total game time to restore
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Time|Save")
	void LoadStateFromSave(const FGameDateTime& InDateTime, double InTotalGameTime);

	// ==================== Events (BlueprintAssignable) ====================

	/** Delegate fired when the game minute changes (fires every game minute) */
	UPROPERTY(BlueprintAssignable, Category = "NPC|Time|Events")
	FOnMinuteChanged OnMinuteChangedDelegate;

	/** Delegate fired when the game hour changes */
	UPROPERTY(BlueprintAssignable, Category = "NPC|Time|Events")
	FOnHourChanged OnHourChangedDelegate;

	/** Delegate fired when the game day changes */
	UPROPERTY(BlueprintAssignable, Category = "NPC|Time|Events")
	FOnDayChanged OnDayChangedDelegate;

	/** Delegate fired when the game season changes */
	UPROPERTY(BlueprintAssignable, Category = "NPC|Time|Events")
	FOnSeasonChanged OnSeasonChangedDelegate;

	/** Delegate fired when time is skipped (not during normal advancement) */
	UPROPERTY(BlueprintAssignable, Category = "NPC|Time|Events")
	FOnTimeSkipped OnTimeSkippedDelegate;

	/** Delegate fired when pause state changes */
	UPROPERTY(BlueprintAssignable, Category = "NPC|Time|Events")
	FOnTimePauseStateChanged OnTimePauseStateChangedDelegate;

protected:
	// ==================== Internal State ====================

	/** Clock configuration */
	UPROPERTY()
	FGameClockConfig Config;

	/** Current date/time */
	UPROPERTY()
	FGameDateTime CurrentDateTime;

	/** Accumulated fractional minutes (for smooth time advancement) */
	float AccumulatedMinutes = 0.0f;

	/** Total elapsed game time in seconds */
	double TotalGameTimeSeconds = 0.0;

	/** Set of active pause reasons */
	TSet<FName> PauseReasons;

	/** Cached pause state */
	bool bIsPaused = false;

	// ==================== Internal Methods ====================

	/**
	 * Advance time by one minute and fire appropriate events.
	 */
	void AdvanceOneMinute();

	/**
	 * Broadcast minute boundary event.
	 */
	void BroadcastMinuteBoundary();

	/**
	 * Broadcast hour boundary event.
	 */
	void BroadcastHourBoundary();

	/**
	 * Broadcast day boundary event.
	 */
	void BroadcastDayBoundary();

	/**
	 * Broadcast season boundary event.
	 */
	void BroadcastSeasonBoundary();

	/**
	 * Update the cached pause state and fire event if changed.
	 */
	void UpdatePauseState();

	/**
	 * Load configuration from settings.
	 */
	void LoadConfigFromSettings();
};
