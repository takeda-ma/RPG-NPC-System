# NPCFramework Phase 1 - Time System Testing Guide

## Overview

This document summarizes all Phase 1 files and provides step-by-step instructions for verifying the Time System implementation in Unreal Engine Editor.

---

## Phase 1 File Summary

### 1. Time Types (`Public/Time/GameClockTypes.h`)

**Purpose**: Defines all time-related data structures and delegates.

**Key Contents**:
```cpp
// Delegates (events you can subscribe to)
FOnMinuteChanged      // Fires every game minute with int32 NewMinute (0-1439)
FOnHourChanged        // Fires every game hour with int32 NewHour (0-23)
FOnDayChanged         // Fires every game day with int32 NewDay, int32 NewSeason
FOnSeasonChanged      // Fires every season change with int32 NewSeason (0-3)
FOnTimePauseStateChanged // Fires when pause state changes with bool bIsPaused

// Enums
EGameSeason { Spring=0, Summer=1, Fall=2, Winter=3 }

// Structs
FGameDateTime {
    Year, Season, Day, Hour, Minute
    GetMinuteOfDay() -> int32 (0-1439)
    GetNormalizedTimeOfDay() -> float (0.0-1.0)
    ToString() -> FString
}

FGameClockConfig {
    TimeScale          // Game minutes per real second (default: 1.0)
    DaysPerSeason      // Days in each season (default: 28)
    SeasonsPerYear     // Seasons per year (default: 4)
    DayStartHour       // Hour when day starts after sleep (default: 6)
    DayEndHour         // Hour when forced sleep occurs (default: 2)
}
```

---

### 2. Time Interface (`Public/Time/INPCTimeSource.h`)

**Purpose**: Abstract interface for time providers. Allows injecting custom time systems.

**Key Methods**:
```cpp
// Time Queries
GetGameTimeSeconds() -> double      // Total elapsed game time
GetTimeOfDayNormalized() -> float   // 0.0 (midnight) to 1.0 (next midnight)
GetCurrentMinute() -> int32         // 0-1439 (minute of day)
GetCurrentHour() -> int32           // 0-23
GetCurrentDay() -> int32            // Day number
GetCurrentSeason() -> int32         // 0-3
GetCurrentYear() -> int32           // Year number
GetCurrentDateTime() -> FGameDateTime

// State
IsPaused() -> bool
GetTimeScale() -> float

// Events (return delegate references)
OnMinuteChanged() -> FOnMinuteChanged&
OnHourChanged() -> FOnHourChanged&
OnDayChanged() -> FOnDayChanged&
OnSeasonChanged() -> FOnSeasonChanged&
```

---

### 3. Game Clock Subsystem (`Public/Time/GameClockSubsystem.h` + `Private/Time/GameClockSubsystem.cpp`)

**Purpose**: Default implementation of INPCTimeSource. Provides Stardew Valley-style time management.

**Key Features**:
- Inherits from `UWorldSubsystem` (auto-created per world)
- Implements `FTickableGameObject` (ticks every frame)
- Implements `INPCTimeSource` interface

**Public Methods (BlueprintCallable)**:
```cpp
// Time Control
PauseTime(FName Reason)           // Pause with reason tag
ResumeTime(FName Reason)          // Resume by removing reason
ForceResumeTime()                 // Clear all pause reasons
AdvanceTime(int32 Minutes)        // Skip forward by minutes
SkipToTime(int32 TargetMinute)    // Jump to specific time of day
SkipToNextDay()                   // Jump to next morning
SetTimeScale(float NewScale)      // Change time speed
SetDateTime(FGameDateTime)        // Set exact date/time

// Configuration
GetConfig() -> FGameClockConfig
SetConfig(FGameClockConfig)

// Query Helpers
IsDaytime() -> bool
IsNighttime() -> bool
GetPauseReasonCount() -> int32
HasPauseReason(FName) -> bool

// Save/Load
GetStateForSave(FGameDateTime&, double&)
LoadStateFromSave(FGameDateTime, double)
```

**Additional Events**:
```cpp
OnTimeSkippedDelegate    // FOnTimeSkipped(int32 MinutesSkipped, bool bDayChanged)
OnTimePauseStateChangedDelegate  // FOnTimePauseStateChanged(bool bIsPaused)
```

---

### 4. Framework Settings (`Public/Settings/NPCFrameworkSettings.h` + `Private/Settings/NPCFrameworkSettings.cpp`)

**Purpose**: Plugin configuration via Project Settings.

**Location in Editor**: `Project Settings -> Plugins -> NPC Framework`

**Key Properties**:
```cpp
// Time System
bUseBuiltInGameClock = true       // Use GameClockSubsystem
CustomTimeSourceClass             // Custom time source (if not using built-in)
DefaultClockConfig                // FGameClockConfig defaults
StartingDateTime                  // Initial date/time for new games

// Existence System (for Phase 3)
SpatialCellSize = 1000           // Spatial hash cell size in cm
MaxEventsPerFrame = 10           // Event processing limit

// Visual System (for Phase 4)
ProxyPoolSize = 50               // V1 tier pool
InteractivePoolSize = 20         // V2 tier pool
HighFidelityPoolSize = 5         // V3 tier pool
TierEvaluationInterval = 0.5f    // Seconds between tier checks
DefaultV1PromoteDistance = 2500  // Distance thresholds
DefaultV1DemoteDistance = 3000
DefaultV2PromoteDistance = 800
DefaultV2DemoteDistance = 1000

// Asset Discovery
NPCDefinitionPaths               // Paths to scan for NPC definitions
NPCSchedulePaths                 // Paths to scan for schedules
VisualArchetypePaths             // Paths to scan for archetypes

// Debug
bEnableDebugLogging = false
bDrawDebugVisuals = false
```

---

## Testing in Unreal Engine Editor

### Step 1: Compile and Load Plugin

1. **Compile the project** in Visual Studio or via UE Editor
2. **Open the Editor** and verify plugin is loaded:
   - Go to `Edit -> Plugins`
   - Search for "NPC Framework"
   - Ensure it's enabled (should be by default)

3. **Check Output Log** for:
   ```
   LogNPCGameClock: GameClockSubsystem initialized. Starting at Year 1, Spring Day 1, 06:00, TimeScale: 1.00
   ```

---

### Step 2: Verify Project Settings

1. Go to `Edit -> Project Settings`
2. Scroll to `Plugins` section
3. Click on `NPC Framework`
4. You should see all the settings categories:
   - Time
   - Time > Default Clock
   - Existence
   - Visuals > Pooling
   - Visuals > Performance
   - Visuals > Distances
   - Assets
   - Debug

5. **Test changing settings**:
   - Change `Time Scale` to 10.0 (10 game minutes per real second)
   - Change `Starting Date/Time` to Year 2, Summer, Day 15, 12:00

---

### Step 3: Create Test Blueprint

1. **Create a new Actor Blueprint**:
   - Right-click in Content Browser -> Blueprint Class -> Actor
   - Name it `BP_TimeSystemTest`

2. **Add Event Graph logic**:

```
Event BeginPlay
    |
    v
Get Game Clock Subsystem (from World)
    |
    v
Bind Event to On Hour Changed
    |
    v
[Custom Event: OnHourChanged]
        |
        v
    Print String: "Hour changed to: " + NewHour
```

**Blueprint Node Setup**:

```
[Event BeginPlay]
    |
    +---> [Get World] ---> [Get Subsystem] (Class: GameClockSubsystem)
              |
              +---> [Bind Event to On Hour Changed]
                        |
                        Target: GameClockSubsystem reference
                        Event: Create custom event "OnHourChanged"
```

3. **Add more event bindings**:
   - `On Minute Changed` -> Print "Minute: X"
   - `On Day Changed` -> Print "Day X of Season Y"
   - `On Time Pause State Changed` -> Print "Time Paused/Resumed"

---

### Step 4: Test Time Queries

Add to your test Blueprint:

```
[Event Tick]
    |
    +---> [Get Game Clock Subsystem]
              |
              +---> [Get Current Date Time]
                        |
                        +---> [Break FGameDateTime]
                                  |
                                  +---> [Format Text] "Y{Year} S{Season} D{Day} {Hour}:{Minute}"
                                            |
                                            +---> [Print String] (Duration: 0.0)
```

---

### Step 5: Test Time Control Functions

Create a simple UI or use console commands:

**Blueprint Test Functions**:

```
// Test Pause
[Input Action: P Key]
    |
    +---> [Get Game Clock Subsystem]
              |
              +---> [Pause Time] (Reason: "TestPause")
              |
              +---> [Print String] "Time Paused"

// Test Resume
[Input Action: R Key]
    |
    +---> [Get Game Clock Subsystem]
              |
              +---> [Resume Time] (Reason: "TestPause")
              |
              +---> [Print String] "Time Resumed"

// Test Skip to Next Day
[Input Action: N Key]
    |
    +---> [Get Game Clock Subsystem]
              |
              +---> [Skip To Next Day]
              |
              +---> [Print String] "Skipped to next day"

// Test Advance Time
[Input Action: T Key]
    |
    +---> [Get Game Clock Subsystem]
              |
              +---> [Advance Time] (Minutes: 60)
              |
              +---> [Print String] "Advanced 1 hour"
```

---

### Step 6: Test in PIE (Play In Editor)

1. **Place your test actor** in the level
2. **Press Play**
3. **Observe**:
   - Time advancing (check print strings)
   - Hour change events firing
   - Day/Season transitions

4. **Test controls**:
   - Press P to pause, R to resume
   - Press N to skip to next day
   - Press T to advance 1 hour

5. **Verify in Output Log**:
   ```
   LogNPCGameClock: Hour changed: 07:00
   LogNPCGameClock: Hour changed: 08:00
   ...
   LogNPCGameClock: Day changed: Year 1, Spring Day 2, 06:00
   ```

---

### Step 7: Test Save/Load (Optional)

Create Blueprint functions to test save/load:

```
// Save State
[Get Game Clock Subsystem]
    |
    +---> [Get State For Save]
              |
              Out DateTime: Store in variable
              Out Total Game Time: Store in variable

// Load State
[Get Game Clock Subsystem]
    |
    +---> [Load State From Save]
              |
              In DateTime: From saved variable
              In Total Game Time: From saved variable
```

---

## Expected Behavior Checklist

| Test | Expected Result |
|------|-----------------|
| Plugin loads | "GameClockSubsystem initialized" in log |
| Settings visible | NPC Framework section in Project Settings |
| Time advances | Minute/Hour events fire at correct intervals |
| Pause works | Time stops, events stop firing |
| Resume works | Time resumes from where it paused |
| Multiple pause reasons | Time only resumes when ALL reasons removed |
| Skip to next day | Jumps to DayStartHour (default 6:00) |
| Advance time | Fires all intermediate events |
| Day overflow | Day 29 becomes Day 1 of next season |
| Season overflow | Season 4 becomes Season 0 (Spring) of next year |
| Time scale change | Higher values = faster time |

---

## Troubleshooting

### Plugin Not Loading
- Check `Plugins/NPCFramework/NPCFramework.uplugin` exists
- Verify module names match in .uplugin and Build.cs files
- Check Output Log for compilation errors

### Subsystem Not Created
- Verify `bUseBuiltInGameClock = true` in settings
- Check `ShouldCreateSubsystem` is returning true
- Ensure you're in a valid game world (not editor-only)

### Events Not Firing
- Verify TimeScale > 0
- Check time is not paused
- Ensure delegate bindings are correct

### Time Not Advancing
- Check `IsPaused()` returns false
- Verify `Tick()` is being called (add log statement)
- Check `AccumulatedMinutes` is incrementing

---

## Console Commands (Optional Enhancement)

You can add console commands in your game module for quick testing:

```cpp
// In your game module or a cheat manager
static FAutoConsoleCommand CmdSetTimeScale(
    TEXT("NPC.SetTimeScale"),
    TEXT("Set game time scale"),
    FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
    {
        if (Args.Num() > 0)
        {
            float Scale = FCString::Atof(*Args[0]);
            if (GWorld)
            {
                if (UGameClockSubsystem* Clock = GWorld->GetSubsystem<UGameClockSubsystem>())
                {
                    Clock->SetTimeScale(Scale);
                }
            }
        }
    })
);
```

---

## Next Steps

Once Phase 1 testing is complete and verified:
1. ✅ Time advances correctly
2. ✅ Events fire at boundaries
3. ✅ Pause/Resume works
4. ✅ Time skip functions work
5. ✅ Settings are accessible

Proceed to **Phase 2: NPC Data Model** which includes:
- `NPCExistenceTypes.h` - Enums and runtime structs
- `NPCDefinition.h/cpp` - Primary data asset for NPC identity
- `NPCScheduleAsset.h/cpp` - Daily schedule definitions
- `NPCRouteAsset.h/cpp` - Waypoint-based routes
- `NPCAnchorActor.h/cpp` - World-placed location markers
