# 🎮 NPC Framework Designer Guide

> *Welcome, fellow world-builder! This guide will walk you through creating living, breathing NPCs for your game. By the end, you'll have Lykan the Blacksmith hammering away at his forge by day and relaxing under a tree by night. Let's bring your world to life!*

---

## 📚 Table of Contents

1. [Overview - How the System Works](#overview---how-the-system-works)
2. [Phase 1: The Game Clock](#phase-1-the-game-clock)
3. [Phase 2: NPC Existence](#phase-2-npc-existence)
4. [Phase 3: NPC Visuals](#phase-3-npc-visuals)
5. [Tutorial: Creating Lykan the Blacksmith](#tutorial-creating-lykan-the-blacksmith)
6. [Quick Reference](#quick-reference)

---

## Overview - How the System Works

The NPC Framework is built on three pillars:

```
┌─────────────────────────────────────────────────────────────────┐
│                     NPC FRAMEWORK ARCHITECTURE                   │
├─────────────────────────────────────────────────────────────────┤
│                                                                  │
│   ┌──────────────┐    ┌──────────────┐    ┌──────────────┐     │
│   │  GAME CLOCK  │───▶│  EXISTENCE   │───▶│   VISUALS    │     │
│   │  Subsystem   │    │  Subsystem   │    │  Subsystem   │     │
│   └──────────────┘    └──────────────┘    └──────────────┘     │
│         │                    │                    │             │
│         ▼                    ▼                    ▼             │
│   ┌──────────────┐    ┌──────────────┐    ┌──────────────┐     │
│   │ Time of Day  │    │ NPC Location │    │ Spawned NPC  │     │
│   │ Hour/Minute  │    │ Schedule     │    │ Actors       │     │
│   │ Season/Day   │    │ State Flags  │    │ Animations   │     │
│   └──────────────┘    └──────────────┘    └──────────────┘     │
│                                                                  │
└─────────────────────────────────────────────────────────────────┘
```

**Think of it like this:**
- 🕐 **Game Clock** = The heartbeat of your world (what time is it?)
- 📍 **Existence** = The brain (where should NPCs be and what are they doing?)
- 👁️ **Visuals** = The body (spawn the actual actors players can see)

---

## Phase 1: The Game Clock

### What is the Game Clock?

The Game Clock is a **World Subsystem** that manages time in your game. It's like having a magical clock tower that everyone in your world can hear!

### Key Features

| Feature | Description |
|---------|-------------|
| **Time Scale** | How fast time passes (1.0 = 1 game minute per real second) |
| **Pause System** | Multiple systems can pause time independently |
| **Events** | Broadcasts when minute/hour/day/season changes |
| **Save/Load** | Remembers the time when you save the game |

### Accessing the Clock in Blueprint

```
Get World → Get Subsystem → Game Clock Subsystem
```

### Available Functions

| Function | What it Does |
|----------|--------------|
| `Get Current Hour` | Returns 0-23 |
| `Get Current Minute` | Returns 0-59 |
| `Get Current Day` | Returns the day number |
| `Get Current Season` | Returns 0-3 (Spring, Summer, Fall, Winter) |
| `Is Daytime` | True if between 6:00 and 20:00 |
| `Pause Time` | Pauses with a reason tag (e.g., "Dialogue") |
| `Resume Time` | Removes a pause reason |
| `Advance Time` | Skip forward by X minutes |
| `Skip To Next Day` | Jump to 6:00 AM next day |

### Events You Can Bind To

| Event | When it Fires |
|-------|---------------|
| `On Minute Changed` | Every game minute |
| `On Hour Changed` | Every game hour |
| `On Day Changed` | When a new day starts |
| `On Season Changed` | When the season changes |
| `On Time Paused/Resumed` | When pause state changes |

### Example: Displaying Time in UI

```
Event Tick
    ↓
Get Game Clock Subsystem
    ↓
Get Current Hour → Format as "HH"
Get Current Minute → Format as "MM"
    ↓
Set Text: "HH:MM"
```

---

## Phase 2: NPC Existence

### What is NPC Existence?

The Existence system tracks **where every NPC should be** at any given time, without actually spawning them all. It's like having a master schedule book for your entire town!

### The Data Assets You'll Create

```
┌─────────────────────────────────────────────────────────────────┐
│                        DATA ASSET FLOW                           │
├─────────────────────────────────────────────────────────────────┤
│                                                                  │
│   ┌──────────────────┐                                          │
│   │  NPC Definition  │ ◄── The NPC's identity card              │
│   │  (DA_Lykan)      │                                          │
│   └────────┬─────────┘                                          │
│            │                                                     │
│            ├──────────────────┐                                  │
│            ▼                  ▼                                  │
│   ┌──────────────────┐  ┌──────────────────┐                    │
│   │  Schedule Asset  │  │  Visual Archetype│                    │
│   │  (SCH_Lykan)     │  │  (VA_Lykan)      │                    │
│   └──────────────────┘  └──────────────────┘                    │
│                                                                  │
└─────────────────────────────────────────────────────────────────┘
```

### Step 1: Create Anchor Actors

**Anchors** are invisible markers in your level that tell NPCs where to go.

1. In your level, place an `NPC Anchor Actor`
2. Set the `Anchor Id` (e.g., "LykansSteelworks_Counter")
3. Optionally set a facing direction

**Common Anchor Types:**
- Shop counters
- Beds (for sleeping)
- Work stations
- Rest spots (benches, trees)
- Home locations

### Step 2: Create a Schedule Asset

**Right-click in Content Browser → Miscellaneous → Data Asset → NPC Schedule Asset**

A schedule is a list of **entries** that define what the NPC does throughout the day:

| Property | Description | Example |
|----------|-------------|---------|
| `Start Time of Day` | When this activity starts (in minutes, 0-1439) | 480 = 8:00 AM |
| `End Time of Day` | When this activity ends | 1200 = 8:00 PM |
| `Segment Type` | What the NPC is doing | ShopKeeping |
| `Anchor Id` | Where the NPC should be | "LykansSteelworks_Counter" |
| `Speed` | How fast they walk (cm/s) | 200 |

**Time Conversion Cheat Sheet:**
| Time | Minutes |
|------|---------|
| 6:00 AM | 360 |
| 8:00 AM | 480 |
| 12:00 PM | 720 |
| 6:00 PM | 1080 |
| 8:00 PM | 1200 |
| 10:00 PM | 1320 |
| Midnight | 0 or 1440 |

### Step 3: Create an NPC Definition

**Right-click in Content Browser → Miscellaneous → Data Asset → NPC Definition**

| Property | Description | Example |
|----------|-------------|---------|
| `NPC Id` | Auto-generated unique ID | Click "Generate NPC Id" |
| `Display Name` | Name shown to players | "Lykan" |
| `Internal Name` | Code-friendly name | "Lykan_Blacksmith" |
| `Schedule Asset` | Reference to schedule | SCH_Lykan |
| `Home Anchor Id` | Where they live | "LykansHome_Bed" |
| `Work Anchor Id` | Where they work | "LykansSteelworks_Counter" |
| `Is Talkable` | Can player talk to them? | ✓ |
| `Has Shop` | Do they sell items? | ✓ |

### Segment Types Explained

| Type | Use For | Animation State |
|------|---------|-----------------|
| `Idle at Anchor` | Standing around | Idle |
| `Walk Route` | Moving between locations | Walking |
| `Work Loop` | Working with micro-movement | Working |
| `Sleep` | Sleeping at home | Sleeping |
| `Shop Keeping` | Running a shop | Shopping/Working |
| `Custom` | Game-specific behaviors | Custom |

---

## Phase 3: NPC Visuals

### What are NPC Visuals?

The Visual system **spawns and despawns** actual NPC actors based on player proximity. No more 1000 actors killing your framerate!

### Visual Tiers

| Tier | Distance | What Happens |
|------|----------|--------------|
| V0 - None | Far away | No actor spawned |
| V1 - Standard | Within spawn distance | Actor spawned, normal LOD |
| V2 - Interactive | Very close | High detail, can interact |

### Create a Visual Archetype

**Right-click in Content Browser → Miscellaneous → Data Asset → NPC Visual Archetype**

| Property | Description | Example |
|----------|-------------|---------|
| `Archetype Id` | Unique identifier | "Lykan_Blacksmith" |
| `NPC Actor Class` | Your NPC Blueprint | BP_Lykan_The_Blacksmith |
| `Spawn Distance` | When to spawn (cm) | 5000 |
| `Despawn Distance` | When to despawn (cm) | 6000 |
| `Interactive Distance` | When to upgrade to V2 | 300 |
| `Default Walk Speed` | Movement speed | 200 |
| `Default Run Speed` | Running speed | 400 |

### The NPC Blueprint

Your NPC Blueprint (e.g., `BP_Lykan_The_Blacksmith`) should:

1. **Implement `INPCVisualInterface`** (Add in Class Settings → Interfaces)
2. Have a **Skeletal Mesh Component** with your character
3. Have an **Animation Blueprint** (e.g., `ABP_Lykan`)
4. Optionally have an **AI Controller** for NavMesh movement

### Interface Events to Implement

| Event | When Called | What to Do |
|-------|-------------|------------|
| `Initialize From Definition` | When spawned | Store NPC ID, set up dialogue |
| `On Schedule Segment Changed` | Activity changes | Update animation state, move to location |
| `Set Target Location` | Need to move | Use AI Move To |
| `On Interaction Started` | Player talks | Face player, stop moving |
| `On Interaction Ended` | Dialogue ends | Resume normal behavior |
| `On Despawning` | About to despawn | Save any state |

---

## Tutorial: Creating Lykan the Blacksmith

Let's create Lykan step by step! 🔨

### Lykan's Requirements

- Works at "Lykans Steelworks" from 8:00 AM to 8:00 PM
- Rests under a tree after work
- Has different dialogue when working vs resting
- Uses `ABP_Lykan` for animations

### Step 1: Place the Anchors

In your level, place two `NPC Anchor Actor`:

**Anchor 1: The Shop Counter**
- `Anchor Id`: `LykansSteelworks_Counter`
- `Display Name`: "Lykan's Shop Counter"
- Position: At the shop counter
- `Use Facing Direction`: ✓ (face customers)

**Anchor 2: The Resting Spot**
- `Anchor Id`: `Lykan_RestSpot_Tree`
- `Display Name`: "Lykan's Favorite Tree"
- Position: Under a nice tree
- `Use Facing Direction`: ✗

### Step 2: Create the Schedule

**Create: `Content/NPC/Schedules/SCH_Lykan`**

| Entry | Start | End | Type | Anchor |
|-------|-------|-----|------|--------|
| Work | 480 (8:00) | 1200 (20:00) | ShopKeeping | LykansSteelworks_Counter |
| Rest | 1200 (20:00) | 480 (8:00) | IdleAtAnchor | Lykan_RestSpot_Tree |

**In the Editor:**

```
Schedule Name: "Lykan's Daily Schedule"
Description: "Lykan works at his forge during the day and rests under a tree at night."

Entries:
  [0] Work Shift
      Start Time of Day: 480
      End Time of Day: 1200
      Segment Type: ShopKeeping
      Anchor Id: LykansSteelworks_Counter
      Speed: 200
      
  [1] Evening Rest
      Start Time of Day: 1200
      End Time of Day: 480
      Segment Type: IdleAtAnchor
      Anchor Id: Lykan_RestSpot_Tree
      Speed: 200

Default Anchor Id: Lykan_RestSpot_Tree
Default Segment Type: IdleAtAnchor
```

### Step 3: Create the Visual Archetype

**Create: `Content/NPC/VisualArchetypes/VA_Lykan`**

```
Archetype Id: Lykan_Blacksmith
Display Name: "Lykan the Blacksmith"

NPC Actor Class: BP_Lykan_The_Blacksmith

Distance Config:
  Spawn Distance: 5000
  Despawn Distance: 6000
  Interactive Distance: 300

Default Animation State: Idle
Default Walk Speed: 200
Default Run Speed: 400
```

### Step 4: Create the NPC Definition

**Create: `Content/NPC/Definitions/DA_Lykan`**

```
NPC Id: [Click "Generate NPC Id"]
Display Name: "Lykan"
Internal Name: Lykan_Blacksmith

Schedule Asset: SCH_Lykan
Home Anchor Id: Lykan_RestSpot_Tree
Work Anchor Id: LykansSteelworks_Counter

Visual Archetype Id: Lykan_Blacksmith
Visual Archetype: VA_Lykan

Is Talkable: ✓
Has Shop: ✓
Can Give Quests: ✗
Is Essential: ✓
Starts Active: ✓
```

### Step 5: Set Up the Blueprint

**In `BP_Lykan_The_Blacksmith`:**

1. **Add Interface**: Class Settings → Interfaces → Add `NPC Visual Interface`

2. **Add Variables**:
   - `NPCId` (Guid)
   - `CurrentSegmentType` (ENPCSegmentType)
   - `IsInteracting` (Boolean)

3. **Implement Initialize From Definition**:
```
Event Initialize From Definition (Definition, NPCId)
    ↓
Set NPCId = NPCId
    ↓
[Store any other data you need from Definition]
```

4. **Implement On Schedule Segment Changed**:
```
Event On Schedule Segment Changed (NewSegmentType, TargetLocation)
    ↓
Set CurrentSegmentType = NewSegmentType
    ↓
Branch: NewSegmentType == ShopKeeping?
    ├─ True: Set Animation State to "Working"
    └─ False: Set Animation State to "Idle"
    ↓
AI Move To (TargetLocation)
```

5. **Implement On Interaction Started**:
```
Event On Interaction Started (InteractingActor)
    ↓
Set IsInteracting = True
    ↓
Stop Movement
    ↓
Face Actor (InteractingActor)
    ↓
Branch: CurrentSegmentType == ShopKeeping?
    ├─ True: Show Shop Dialogue ("What do you want?")
    └─ False: Show Rest Dialogue (Random: "How are you doing?..." or "I am resting...")
```

### Step 6: Set Up the Animation Blueprint

**In `ABP_Lykan`:**

1. **Add Interface**: Class Settings → Interfaces → Add `NPC Animation Interface`

2. **Add Variables**:
   - `AnimationState` (ENPCAnimationState)
   - `MovementSpeed` (Float)
   - `IsMoving` (Boolean)

3. **Implement Set Animation State**:
```
Event Set Animation State (NewState)
    ↓
Set AnimationState = NewState
```

4. **State Machine**:
```
┌─────────────────────────────────────────────────────────────────┐
│                     ANIMATION STATE MACHINE                      │
├─────────────────────────────────────────────────────────────────┤
│                                                                  │
│   ┌──────────┐     IsMoving      ┌──────────┐                   │
│   │   Idle   │ ─────────────────▶│ Walking  │                   │
│   └──────────┘ ◀───────────────── └──────────┘                   │
│        │            !IsMoving                                    │
│        │                                                         │
│        │ AnimState == Working                                    │
│        ▼                                                         │
│   ┌──────────┐                                                   │
│   │ Working  │                                                   │
│   └──────────┘                                                   │
│                                                                  │
└─────────────────────────────────────────────────────────────────┘
```

### Step 7: Register with Asset Manager

**In `Config/DefaultGame.ini`:**

```ini
[/Script/Engine.AssetManagerSettings]
+PrimaryAssetTypesToScan=(PrimaryAssetType="NPCDefinition",AssetBaseClass=/Script/NPCFramework.NPCDefinition,bHasBlueprintClasses=false,bIsEditorOnly=false,Directories=((Path="/Game/NPC/Definitions")))
```

### Step 8: Test It!

1. Play in Editor
2. Open the console: `~`
3. Type: `ShowDebug NPC` (if you've set up debug commands)
4. Watch Lykan work during the day and rest at night!

---

## Quick Reference

### Time Conversion

| Time | Minutes | Formula |
|------|---------|---------|
| HH:MM | Minutes | (HH × 60) + MM |
| 8:30 AM | 510 | (8 × 60) + 30 |

### Segment Types → Animation States

| Segment | Animation |
|---------|-----------|
| IdleAtAnchor | Idle |
| WalkRoute | Walking |
| WorkLoop | Working |
| Sleep | Sleeping |
| ShopKeeping | Shopping/Working |

### Common Anchor Naming Convention

```
{NPCName}_{Location}_{Purpose}

Examples:
- Lykan_Steelworks_Counter
- Lykan_Home_Bed
- Lykan_Park_RestSpot
```

### Dialogue Conditions

```
If CurrentSegmentType == ShopKeeping:
    "What do you want?"
Else:
    Random:
        "How are you doing? Today's a great day isn't it?"
        "I am resting so tomorrow I can serve everyone."
```

---

## 🎉 Congratulations!

You've learned how to:
- ✅ Understand the NPC Framework architecture
- ✅ Use the Game Clock for time-based events
- ✅ Create schedules that define NPC behavior
- ✅ Set up visual archetypes for spawning
- ✅ Implement the NPC interfaces in Blueprints
- ✅ Create Lykan the Blacksmith from scratch!

Now go forth and populate your world with interesting characters! 🌟

---

*Need help? Check the code comments in the C++ files or ask your friendly neighborhood programmer!*
