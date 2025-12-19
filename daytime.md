Here's the complete API for testing a Stardew Valley-style day cycle:

**Time Query:**
- `GetCurrentHour()` - Returns 0-23
- `GetCurrentMinute()` - Returns 0-59
- `GetCurrentDay()` - Returns 1-28
- `GetCurrentSeason()` - Returns 0-3 (Spring/Summer/Fall/Winter)
- `GetCurrentYear()` - Returns year number
- `GetTimeOfDayNormalized()` - Returns 0.0-1.0 (0=midnight, 0.5=noon)

**Day/Night Check:**
- `IsDaytime()` - True if 6AM-8PM (configurable)
- `IsNighttime()` - True if NOT daytime

**Go to Next Day (Sleep):**
- `SkipToNextDay()` - Advances to next day at 6:00 AM

**Time Control:**
- `SetTimeScale(float)` - 1.0=normal, 10.0=10x speed, 60.0=1hr/sec
- `AdvanceTime(int32 Minutes)` - Add minutes with events
- `SkipToTime(int32 TargetMinute)` - Skip to specific time (360=6AM, 720=noon)

**Pause/Resume:**
- `PauseTime(FName Reason)` - Pause with tag
- `ResumeTime(FName Reason)` - Remove pause tag
- `IsPaused()` - Check pause state

**Events to Bind:**
- `OnMinuteChangedDelegate` - Every game minute
- `OnHourChangedDelegate` - Every game hour
- `OnDayChangedDelegate` - Every new day
- `OnSeasonChangedDelegate` - Every new season

**Quick Test Blueprint:**
1. Display: `GetCurrentHour` + `IsDaytime` → Print String
2. Sleep: Press E → `SkipToNextDay`
3. Speed: Press 1/2/3 → `SetTimeScale(1/10/60)`
4. Events: Bind `OnDayChangedDelegate` → Print "New Day!"

