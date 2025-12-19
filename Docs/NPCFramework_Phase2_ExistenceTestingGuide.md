# NPC Framework - Phase 2: NPC Existence Testing Guide

This guide provides step-by-step instructions for testing the NPC Existence system, including setup, test data creation, and validation against requirements.

---

## Table of Contents

1. [Prerequisites](#prerequisites)
2. [Project Configuration](#project-configuration)
3. [Creating Test Data](#creating-test-data)
4. [Blueprint Setup](#blueprint-setup)
5. [Testing Checklist](#testing-checklist)
6. [Debug Commands](#debug-commands)
7. [Troubleshooting](#troubleshooting)

---

## Prerequisites

Before testing Phase 2, ensure:

- [ ] Phase 1 (Day/Time Cycle) is working correctly
- [ ] Project compiles without errors
- [ ] NPCFramework plugin is enabled in your project

---

## Project Configuration

### Step 1: Configure Asset Manager

Add the following to your `Config/DefaultGame.ini` to enable automatic NPC Definition discovery:

```ini
[/Script/Engine.AssetManagerSettings]
+PrimaryAssetTypesToScan=(PrimaryAssetType="NPCDefinition",AssetBaseClass=/Script/NPCFramework.NPCDefinition,bHasBlueprintClasses=false,bIsEditorOnly=false,Directories=((Path="/Game/NPC/Definitions")))
+PrimaryAssetTypesToScan=(PrimaryAssetType="NPCSchedule",AssetBaseClass=/Script/NPCFramework.NPCScheduleAsset,bHasBlueprintClasses=false,bIsEditorOnly=false,Directories=((Path="/Game/NPC/Schedules")))
+PrimaryAssetTypesToScan=(PrimaryAssetType="NPCVisualArchetype",AssetBaseClass=/Script/NPCFramework.NPCVisualArchetype,bHasBlueprintClasses=false,bIsEditorOnly=false,Directories=((Path="/Game/NPC/VisualArchetypes")))
```

### Step 2: Configure Plugin Settings

1. Open **Project Settings** → **Plugins** → **NPC Framework**
2. Configure the following:

| Setting | Recommended Value | Description |
|---------|-------------------|-------------|
| Use Built-in Game Clock | ✓ Enabled | Use the framework's time system |
| Time Scale | 1.0 | 1 game minute = 1 real second |
| Days Per Season | 28 | Standard season length |
| Day Start Hour | 6 | 6:00 AM |
| Day End Hour | 2 | 2:00 AM (next day) |
| Enable Debug Logging | ✓ Enabled | For testing |
| Draw Debug Visuals | ✓ Enabled | For testing |

### Step 3: Create Content Folders

Create the following folder structure in your Content Browser:

```
Content/
  NPC/
    Definitions/       <- NPC Definition assets
    Schedules/         <- Schedule assets
    Routes/            <- Route assets
    VisualArchetypes/  <- Visual archetype assets (Phase 3)
```

---

## Creating Test Data

### Step 1: Create NPC Anchor Actors

Anchors define locations where NPCs can be. Place these in your test level.

1. **Create Anchor Blueprint** (optional, for easier placement):
   - Right-click in Content Browser → Blueprint Class → Select `NPCAnchorActor`
   - Name it `BP_NPCAnchor`

2. **Place Test Anchors in Level**:

   | Anchor ID | Location | Purpose |
   |-----------|----------|---------|
   | `Anchor_Blacksmith_Home` | Near a house | Blacksmith's home |
   | `Anchor_Blacksmith_Shop` | Near a shop building | Blacksmith's workplace |
   | `Anchor_Tavern` | Near tavern | Social location |
   | `Anchor_Market` | Town center | Shopping area |
   | `Anchor_Baker_Home` | Near another house | Baker's home |
   | `Anchor_Baker_Shop` | Near bakery | Baker's workplace |

3. **Configure Each Anchor**:
   - Set unique `AnchorId` (must match schedule references)
   - Set `DisplayName` for editor clarity
   - Set `ArrivalRadius` (default 50cm is fine)
   - Enable `bIsActive`

### Step 2: Create NPC Schedule Assets

1. **Create Schedule Asset**:
   - Right-click in `Content/NPC/Schedules/`
   - Select **Miscellaneous** → **Data Asset**
   - Choose `NPCScheduleAsset`
   - Name it `DA_Schedule_Blacksmith`

2. **Configure Blacksmith Schedule**:

```
Schedule Name: Blacksmith Daily Schedule
Default Anchor Id: Anchor_Blacksmith_Home
Default Segment Type: IdleAtAnchor
Default Speed: 200

Entries:
┌─────────────────────────────────────────────────────────────────┐
│ Entry 1: Sleep                                                  │
│   Start Time: 0 (00:00 midnight)                               │
│   End Time: 360 (06:00 AM)                                     │
│   Segment Type: Sleep                                          │
│   Anchor Id: Anchor_Blacksmith_Home                            │
│   Priority: 0                                                  │
├─────────────────────────────────────────────────────────────────┤
│ Entry 2: Morning at Home                                        │
│   Start Time: 360 (06:00 AM)                                   │
│   End Time: 480 (08:00 AM)                                     │
│   Segment Type: IdleAtAnchor                                   │
│   Anchor Id: Anchor_Blacksmith_Home                            │
│   Priority: 0                                                  │
├─────────────────────────────────────────────────────────────────┤
│ Entry 3: Work at Shop                                           │
│   Start Time: 480 (08:00 AM)                                   │
│   End Time: 1080 (18:00 / 6:00 PM)                             │
│   Segment Type: ShopKeeping                                    │
│   Anchor Id: Anchor_Blacksmith_Shop                            │
│   Priority: 0                                                  │
├─────────────────────────────────────────────────────────────────┤
│ Entry 4: Evening at Tavern                                      │
│   Start Time: 1080 (18:00 / 6:00 PM)                           │
│   End Time: 1320 (22:00 / 10:00 PM)                            │
│   Segment Type: IdleAtAnchor                                   │
│   Anchor Id: Anchor_Tavern                                     │
│   Priority: 0                                                  │
├─────────────────────────────────────────────────────────────────┤
│ Entry 5: Return Home                                            │
│   Start Time: 1320 (22:00 / 10:00 PM)                          │
│   End Time: 1440 (24:00 / midnight)                            │
│   Segment Type: IdleAtAnchor                                   │
│   Anchor Id: Anchor_Blacksmith_Home                            │
│   Priority: 0                                                  │
└─────────────────────────────────────────────────────────────────┘
```

3. **Create Second Schedule** (`DA_Schedule_Baker`):

```
Schedule Name: Baker Daily Schedule
Default Anchor Id: Anchor_Baker_Home

Entries:
- Sleep: 0-300 (00:00-05:00) at Anchor_Baker_Home
- Early Work: 300-720 (05:00-12:00) at Anchor_Baker_Shop (ShopKeeping)
- Lunch Break: 720-780 (12:00-13:00) at Anchor_Tavern
- Afternoon Work: 780-1020 (13:00-17:00) at Anchor_Baker_Shop
- Evening: 1020-1320 (17:00-22:00) at Anchor_Baker_Home
- Sleep: 1320-1440 (22:00-24:00) at Anchor_Baker_Home
```

### Step 3: Create NPC Definition Assets

1. **Create NPC Definition**:
   - Right-click in `Content/NPC/Definitions/`
   - Select **Miscellaneous** → **Data Asset**
   - Choose `NPCDefinition`
   - Name it `DA_NPC_Blacksmith`

2. **Configure Blacksmith NPC**:

```
Identity:
  NPC Id: [Click "Generate NPC Id" button]
  Display Name: "Gideon the Blacksmith"
  Internal Name: Blacksmith_Gideon
  Description: "The town's skilled blacksmith"
  Tags: [Add tags like NPC.Merchant, NPC.Craftsman]

Schedule:
  Schedule Asset: DA_Schedule_Blacksmith
  Home Anchor Id: Anchor_Blacksmith_Home
  Work Anchor Id: Anchor_Blacksmith_Shop
  District Id: TownCenter

Data References:
  Dialogue Handle: [Leave empty for now]
  Quest Handle: [Leave empty for now]
  Shop Handle: [Leave empty for now]

Visuals:
  Visual Archetype Id: [Leave empty for Phase 2]

Flags:
  Is Talkable: ✓
  Has Shop: ✓
  Can Give Quests: ✗
  Is Essential: ✓
  Starts Active: ✓
```

3. **Create Second NPC** (`DA_NPC_Baker`):

```
Identity:
  NPC Id: [Generate new]
  Display Name: "Martha the Baker"
  Internal Name: Baker_Martha

Schedule:
  Schedule Asset: DA_Schedule_Baker
  Home Anchor Id: Anchor_Baker_Home
  Work Anchor Id: Anchor_Baker_Shop

Flags:
  Is Talkable: ✓
  Has Shop: ✓
  Starts Active: ✓
```

### Step 4: Create Route Asset (Optional - for WalkRoute segments)

1. **Create Route Asset**:
   - Right-click in `Content/NPC/Routes/`
   - Select **Miscellaneous** → **Data Asset**
   - Choose `NPCRouteAsset`
   - Name it `DA_Route_HomeToShop`

2. **Configure Route**:
   - Add waypoints with world locations
   - Set `bIsLooping` to false for one-way routes
   - Click "Recalculate Distances" after adding waypoints

---

## Blueprint Setup

### Option A: Debug Visualization Blueprint

Create a Blueprint to visualize NPC positions in real-time:

1. **Create Actor Blueprint**: `BP_NPCDebugVisualizer`

2. **Add Event Tick**:

```
Event Tick
  │
  ├─► Get World Subsystem (UNPCExistenceSubsystem)
  │     │
  │     └─► Get All NPC Ids
  │           │
  │           └─► For Each Loop
  │                 │
  │                 ├─► Evaluate Current Transform (NPC Id)
  │                 │     │
  │                 │     └─► Draw Debug Sphere (Location, 50, Green)
  │                 │
  │                 └─► Get NPC Definition (NPC Id)
  │                       │
  │                       └─► Draw Debug String (Location, Display Name)
```

### Option B: Test GameMode Blueprint

Create a GameMode that logs NPC information:

1. **Create GameMode Blueprint**: `BP_NPCTestGameMode`

2. **On Begin Play**:

```
Event Begin Play
  │
  ├─► Get World Subsystem (UGameClockSubsystem)
  │     │
  │     └─► Bind to OnHourChanged
  │           │
  │           └─► Custom Event: OnHourChanged(NewHour)
  │                 │
  │                 └─► Print String: "Hour changed to: {NewHour}"
  │
  └─► Get World Subsystem (UNPCExistenceSubsystem)
        │
        └─► Print String: "NPC Count: {GetNPCCount}"
```

3. **Add Custom Event for Hour Change**:

```
Custom Event: OnHourChanged (NewHour: int)
  │
  ├─► Get World Subsystem (UNPCExistenceSubsystem)
  │     │
  │     └─► Get All NPC Ids
  │           │
  │           └─► For Each Loop
  │                 │
  │                 ├─► Get Current Segment Type (NPC Id)
  │                 │
  │                 └─► Print String: "NPC {Id} is doing: {SegmentType}"
```

### Option C: Console Commands (C++)

Add to your project's PlayerController or CheatManager:

```cpp
// In your PlayerController.h
UFUNCTION(Exec)
void DebugNPCPositions();

UFUNCTION(Exec)
void DebugNPCSchedule(FString NPCName);

UFUNCTION(Exec)
void SkipToHour(int32 Hour);
```

---

## Testing Checklist

### Core Requirements Validation

Based on your implementation plan, verify these requirements:

#### Requirement 1: Stable NPC Identifiers
- [ ] Each NPC has a unique FGuid that persists across sessions
- [ ] NPCs can be looked up by ID
- [ ] IDs are auto-generated if not set

**Test Steps**:
1. Create 3 NPC Definitions
2. Generate IDs for each
3. Save and reload project
4. Verify IDs remain the same

#### Requirement 2: No Per-Second Ticking
- [ ] NPCExistenceSubsystem does NOT tick every NPC every frame
- [ ] Event heap processes only boundary events
- [ ] Transform evaluation is on-demand

**Test Steps**:
1. Add 100+ NPC Definitions (can duplicate existing)
2. Run game and check profiler
3. Verify no O(N) per-frame loops
4. Check `stat game` for subsystem tick time

#### Requirement 3: Event-Driven Schedule Transitions
- [ ] NPCs change segments at correct times
- [ ] OnNPCSegmentChanged fires when segments change
- [ ] Event heap maintains correct ordering

**Test Steps**:
1. Set time scale to 10x (10 game minutes per second)
2. Watch NPC segment changes
3. Verify transitions happen at scheduled times

#### Requirement 4: Analytic Transform Evaluation
- [ ] `EvaluateTransformAtTime()` returns correct position
- [ ] Position matches current schedule segment
- [ ] No continuous position updates needed

**Test Steps**:
1. Call `EvaluateTransformAtTime()` for an NPC
2. Verify position matches expected anchor
3. Advance time and verify position updates

#### Requirement 5: Data-Driven Lookups
- [ ] NPC Definitions load from Asset Manager
- [ ] Schedule assets are resolved correctly
- [ ] Anchor registry is populated

**Test Steps**:
1. Check log for "NPCExistenceSubsystem initialized with X NPCs"
2. Verify all placed anchors are registered
3. Query NPC definitions by ID

#### Requirement 6: GAS Isolation
- [ ] No ASC created by existence system
- [ ] No GameplayEffects applied
- [ ] No AbilityTasks registered

**Test Steps**:
1. Check NPC actors for ASC components (should be none in Phase 2)
2. Verify no GAS-related logs from NPC system

### Functional Tests

#### Test 1: Basic NPC Registration
```
1. Play in Editor
2. Open Output Log
3. Look for: "NPCExistenceSubsystem initialized with X NPCs"
4. Verify X matches number of NPC Definitions created
```
**Expected**: All NPCs registered successfully

#### Test 2: Anchor Registration
```
1. Place 5 anchors in level with unique IDs
2. Play in Editor
3. Call GetAllAnchorIds() from Blueprint
4. Verify all 5 anchors are listed
```
**Expected**: All anchors registered

#### Test 3: Schedule Segment Transitions
```
1. Set TimeScale to 60 (1 hour per second)
2. Play in Editor
3. Watch Output Log for segment changes
4. Verify Blacksmith:
   - 00:00-06:00: Sleep at Home
   - 06:00-08:00: Idle at Home
   - 08:00-18:00: ShopKeeping at Shop
   - 18:00-22:00: Idle at Tavern
   - 22:00-24:00: Idle at Home
```
**Expected**: Segments change at correct times

#### Test 4: Transform Evaluation
```
1. At 10:00 game time, call EvaluateCurrentTransform(BlacksmithId)
2. Verify position is near Anchor_Blacksmith_Shop
3. At 20:00 game time, call again
4. Verify position is near Anchor_Tavern
```
**Expected**: Positions match schedule

#### Test 5: Day Change
```
1. Set TimeScale to 60
2. Wait for day to change (or use SkipToNextDay)
3. Verify all NPC plans are rebuilt
4. Verify segment indices reset to 0
```
**Expected**: Plans rebuild on day change

#### Test 6: Spatial Query
```
1. Stand near Anchor_Blacksmith_Shop at 10:00
2. Call FindNPCsInRadius(PlayerLocation, 500, true)
3. Verify Blacksmith is in results
4. Move far away and call again
5. Verify Blacksmith is NOT in results
```
**Expected**: Spatial queries return correct NPCs

#### Test 7: State Flags
```
1. Call SetNPCStateFlag(BlacksmithId, "QuestStage", 1)
2. Call GetNPCStateFlag(BlacksmithId, "QuestStage")
3. Verify returns 1
4. Save game, reload
5. Verify flag persists
```
**Expected**: State flags work and persist

#### Test 8: NPC Activation
```
1. Call SetNPCActive(BlacksmithId, false)
2. Verify IsNPCActive returns false
3. Verify EvaluateCurrentTransform returns Identity
4. Call SetNPCActive(BlacksmithId, true)
5. Verify NPC is active again
```
**Expected**: Activation toggle works

### Performance Tests

#### Test P1: Scalability
```
1. Create 500 NPC Definitions (duplicate existing)
2. Play in Editor
3. Check frame time with stat unit
4. Verify no significant frame drops
```
**Target**: <1ms subsystem overhead with 500 NPCs

#### Test P2: Event Heap Efficiency
```
1. With 500 NPCs, set TimeScale to 60
2. Monitor event processing
3. Verify heap operations are O(log N)
```
**Target**: Stable performance regardless of NPC count

---

## Debug Commands

### Blueprint Callable Functions

| Function | Description |
|----------|-------------|
| `GetNPCCount()` | Returns total registered NPCs |
| `GetAllNPCIds()` | Returns array of all NPC GUIDs |
| `GetNPCDefinition(Id)` | Returns NPC Definition asset |
| `EvaluateCurrentTransform(Id)` | Returns NPC's current position |
| `GetCurrentSegmentType(Id)` | Returns what NPC is doing |
| `FindNPCsInRadius(Loc, Radius)` | Spatial query |
| `GetAllAnchorIds()` | Returns all registered anchors |

### Time Control Functions

| Function | Description |
|----------|-------------|
| `SetTimeScale(Scale)` | Change time speed |
| `AdvanceTime(Minutes)` | Skip forward |
| `SkipToNextDay()` | Jump to next morning |
| `PauseTime(Reason)` | Pause with reason |
| `ResumeTime(Reason)` | Resume from reason |

### Console Variables (if implemented)

```
npc.debug.showpositions 1    // Draw NPC positions
npc.debug.showschedules 1    // Log schedule changes
npc.debug.timescale 10       // Set time scale
```

---

## Troubleshooting

### Issue: NPCs Not Registering

**Symptoms**: "NPCExistenceSubsystem initialized with 0 NPCs"

**Solutions**:
1. Check Asset Manager configuration in DefaultGame.ini
2. Verify NPC Definitions are in correct folder
3. Ensure NPCDefinition assets have valid NPCId
4. Check Output Log for loading errors

### Issue: Anchors Not Found

**Symptoms**: NPCs stuck at origin or Identity transform

**Solutions**:
1. Verify anchor actors are placed in level
2. Check AnchorId matches schedule references exactly (case-sensitive)
3. Ensure anchors have `bIsActive = true`
4. Check anchor BeginPlay is called (level must be loaded)

### Issue: Schedule Not Working

**Symptoms**: NPCs don't change segments

**Solutions**:
1. Verify schedule asset is assigned to NPC Definition
2. Check schedule entries cover full 24 hours (0-1440)
3. Verify time system is running (not paused)
4. Check for overlapping schedule entries

### Issue: Performance Problems

**Symptoms**: Frame drops with many NPCs

**Solutions**:
1. Reduce MaxEventsPerFrame in settings
2. Check for accidental per-frame queries
3. Profile with Unreal Insights
4. Verify spatial queries use reasonable radius

---

## Next Steps

After validating Phase 2:

1. **Phase 3: NPC Visuals** - Implement visual spawning/pooling
2. **Integration Testing** - Test with actual game systems
3. **Save/Load Testing** - Verify persistence works correctly
4. **Stress Testing** - Test with 1000+ NPCs

---

## Quick Reference: Time Conversion

| Time | Minutes |
|------|---------|
| 00:00 (Midnight) | 0 |
| 06:00 AM | 360 |
| 08:00 AM | 480 |
| 12:00 PM (Noon) | 720 |
| 18:00 (6 PM) | 1080 |
| 22:00 (10 PM) | 1320 |
| 24:00 (Midnight) | 1440 |

**Formula**: `Minutes = Hour * 60 + Minute`
