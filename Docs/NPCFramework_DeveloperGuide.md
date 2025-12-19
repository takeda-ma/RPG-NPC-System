# 🛠️ NPC Framework Developer Guide

> *A comprehensive guide for developers who want to extend, iterate on, and ship the NPC Framework as a reusable plugin across multiple projects.*

---

## 📚 Table of Contents

1. [Architecture Overview](#architecture-overview)
2. [Plugin Structure](#plugin-structure)
3. [Core Subsystems Deep Dive](#core-subsystems-deep-dive)
4. [Extension Points](#extension-points)
5. [Adding New Features](#adding-new-features)
6. [Integration Patterns](#integration-patterns)
7. [Shipping as a Reusable Plugin](#shipping-as-a-reusable-plugin)
8. [Testing Strategy](#testing-strategy)
9. [Performance Considerations](#performance-considerations)
10. [Troubleshooting](#troubleshooting)

---

## Architecture Overview

### The Three-Layer Architecture

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                           NPC FRAMEWORK LAYERS                               │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                              │
│  ┌────────────────────────────────────────────────────────────────────────┐ │
│  │                         LAYER 3: VISUALS                                │ │
│  │  ┌──────────────────┐  ┌──────────────────┐  ┌──────────────────┐      │ │
│  │  │ NPCVisualSubsystem│  │ INPCVisualInterface│ │ INPCAnimInterface│     │ │
│  │  │ (spawn/despawn)  │  │ (actor callbacks)│  │ (anim callbacks) │      │ │
│  │  └──────────────────┘  └──────────────────┘  └──────────────────┘      │ │
│  └────────────────────────────────────────────────────────────────────────┘ │
│                                    ▲                                         │
│                                    │ Reads transform data                    │
│                                    │                                         │
│  ┌────────────────────────────────────────────────────────────────────────┐ │
│  │                        LAYER 2: EXISTENCE                               │ │
│  │  ┌──────────────────┐  ┌──────────────────┐  ┌──────────────────┐      │ │
│  │  │NPCExistenceSubsys│  │  NPCDefinition   │  │ NPCScheduleAsset │      │ │
│  │  │ (authoritative)  │  │  (identity)      │  │ (daily routine)  │      │ │
│  │  └──────────────────┘  └──────────────────┘  └──────────────────┘      │ │
│  └────────────────────────────────────────────────────────────────────────┘ │
│                                    ▲                                         │
│                                    │ Reads time data                         │
│                                    │                                         │
│  ┌────────────────────────────────────────────────────────────────────────┐ │
│  │                         LAYER 1: TIME                                   │ │
│  │  ┌──────────────────┐  ┌──────────────────┐  ┌──────────────────┐      │ │
│  │  │GameClockSubsystem│  │  INPCTimeSource  │  │  GameClockTypes  │      │ │
│  │  │ (default impl)   │  │  (interface)     │  │  (structs/enums) │      │ │
│  │  └──────────────────┘  └──────────────────┘  └──────────────────┘      │ │
│  └────────────────────────────────────────────────────────────────────────┘ │
│                                                                              │
└─────────────────────────────────────────────────────────────────────────────┘
```

### Key Design Principles

| Principle | Implementation |
|-----------|----------------|
| **No Per-NPC Ticking** | Event-driven min-heap scheduler |
| **On-Demand Evaluation** | `EvaluateTransformAtTime()` computes position analytically |
| **GAS Isolation** | No GameplayAbilities dependencies in core |
| **Data-Driven** | All NPC behavior defined in Data Assets |
| **Loose Coupling** | Interfaces for all cross-layer communication |

---

## Plugin Structure

### Directory Layout

```
Plugins/NPCFramework/
├── NPCFramework.uplugin              # Plugin descriptor
├── Source/
│   ├── NPCFramework/                 # Runtime module
│   │   ├── NPCFramework.Build.cs
│   │   ├── Public/
│   │   │   ├── NPCFramework.h        # Module header
│   │   │   ├── Time/
│   │   │   │   ├── INPCTimeSource.h  # Time interface
│   │   │   │   ├── GameClockSubsystem.h
│   │   │   │   └── GameClockTypes.h
│   │   │   ├── Existence/
│   │   │   │   ├── NPCExistenceSubsystem.h
│   │   │   │   ├── NPCExistenceTypes.h
│   │   │   │   └── NPCAnchorActor.h
│   │   │   ├── Data/
│   │   │   │   ├── NPCDefinition.h
│   │   │   │   ├── NPCScheduleAsset.h
│   │   │   │   └── NPCRouteAsset.h
│   │   │   ├── Visuals/
│   │   │   │   ├── NPCVisualSubsystem.h
│   │   │   │   ├── NPCVisualTypes.h
│   │   │   │   ├── NPCVisualArchetype.h
│   │   │   │   ├── NPCVisualInterface.h
│   │   │   │   └── NPCAnimationInterface.h
│   │   │   └── Settings/
│   │   │       └── NPCFrameworkSettings.h
│   │   └── Private/
│   │       └── [Implementation files]
│   │
│   └── NPCFrameworkEditor/           # Editor module (optional)
│       ├── NPCFrameworkEditor.Build.cs
│       └── [Editor utilities]
│
└── Content/                          # Sample assets (optional)
    └── [Example NPCs, schedules]
```

### Module Dependencies

```cpp
// NPCFramework.Build.cs
PublicDependencyModuleNames.AddRange(new string[]
{
    "Core",
    "CoreUObject",
    "Engine",
    "GameplayTags",      // For tag-based conditions
    "DeveloperSettings"  // For plugin settings
});

// NO GameplayAbilities dependency!
```

---

## Core Subsystems Deep Dive

### 1. GameClockSubsystem

**Location:** `Time/GameClockSubsystem.h`

**Purpose:** Manages game time with Stardew Valley-style progression.

**Key APIs:**

```cpp
// Get current time
int32 GetCurrentHour() const;
int32 GetCurrentMinute() const;
int32 GetCurrentDay() const;
int32 GetCurrentSeason() const;
double GetGameTimeSeconds() const;

// Control time
void PauseTime(FName Reason);
void ResumeTime(FName Reason);
void AdvanceTime(int32 Minutes);
void SkipToNextDay();
void SetTimeScale(float NewScale);

// Events (bind to these)
FOnMinuteChanged& OnMinuteChanged();
FOnHourChanged& OnHourChanged();
FOnDayChanged& OnDayChanged();
FOnSeasonChanged& OnSeasonChanged();
```

**Extension Point:** Implement `INPCTimeSource` for custom time systems.

### 2. NPCExistenceSubsystem

**Location:** `Existence/NPCExistenceSubsystem.h`

**Purpose:** Authoritative source for NPC positions and states.

**Key APIs:**

```cpp
// NPC Management
bool RegisterNPCDefinition(UNPCDefinition* Definition);
void UnregisterNPC(const FGuid& NPCId);
UNPCDefinition* GetNPCDefinition(const FGuid& NPCId) const;
const FNPCRecord* GetNPCRecord(const FGuid& NPCId) const;

// Transform Evaluation (THE core function)
FTransform EvaluateTransformAtTime(const FGuid& NPCId, double GameTimeSeconds) const;
FTransform EvaluateCurrentTransform(const FGuid& NPCId) const;

// Schedule Management
void InvalidatePlanForNPC(const FGuid& NPCId);
void NotifyQuestStageChanged(FName QuestId);
void FastForwardToNow(const FGuid& NPCId);

// State Flags
void SetNPCStateFlag(const FGuid& NPCId, FName FlagName, int32 Value);
int32 GetNPCStateFlag(const FGuid& NPCId, FName FlagName) const;

// Spatial Queries
TArray<FNPCSpatialQueryResult> FindNPCsInRadius(const FVector& Location, float Radius, bool bActiveOnly = true) const;
```

**Event Scheduler:**

```cpp
// Internal min-heap for schedule transitions
TArray<FNPCEvent> EventHeap;

// Events are processed when their time arrives
void ProcessPendingEvents();
void ScheduleNextEvent(const FGuid& NPCId);
void ProcessNPCEvent(const FNPCEvent& Event);
```

### 3. NPCVisualSubsystem (To Be Implemented)

**Location:** `Visuals/NPCVisualSubsystem.h`

**Purpose:** Spawns/despawns NPC actors based on player proximity.

**Planned APIs:**

```cpp
// Visual Management
void EnsureVisualTier(const FGuid& NPCId, ENPCVisualTier Tier);
void ReleaseVisual(const FGuid& NPCId);
AActor* GetVisualActor(const FGuid& NPCId) const;

// Interaction
void OnPlayerInteract(const FGuid& NPCId);
void OnPlayerStopInteract(const FGuid& NPCId);

// Events
FOnNPCVisualSpawned OnNPCVisualSpawned;
FOnNPCVisualDespawned OnNPCVisualDespawned;
FOnNPCVisualTierChanged OnNPCVisualTierChanged;
```

---

## Extension Points

### 1. Custom Time Source

Implement `INPCTimeSource` if you have an existing time system:

```cpp
UCLASS()
class UMyGameTimeSubsystem : public UWorldSubsystem, public INPCTimeSource
{
    GENERATED_BODY()
    
public:
    // Implement all INPCTimeSource methods
    virtual double GetGameTimeSeconds() const override;
    virtual int32 GetCurrentHour() const override;
    virtual int32 GetCurrentMinute() const override;
    // ... etc
};
```

Then configure in settings to use your implementation.

### 2. Custom Segment Types

Add new segment types in `NPCExistenceTypes.h`:

```cpp
UENUM(BlueprintType)
enum class ENPCSegmentType : uint8
{
    IdleAtAnchor,
    WalkRoute,
    WorkLoop,
    Sleep,
    ShopKeeping,
    Custom,
    
    // Add your custom types
    Fishing UMETA(DisplayName = "Fishing"),
    Farming UMETA(DisplayName = "Farming"),
    Combat UMETA(DisplayName = "Combat Patrol")
};
```

Then handle them in `EvaluateTransformAtTime()`:

```cpp
FTransform UNPCExistenceSubsystem::EvaluateTransformAtTime(...) const
{
    switch (Segment->SegmentType)
    {
    case ENPCSegmentType::Fishing:
        return EvaluateFishingTransform(*Record, *Segment, GameTime);
    // ...
    }
}
```

### 3. Custom Visual Interfaces

Extend `INPCVisualInterface` for game-specific callbacks:

```cpp
// In your game module
UINTERFACE(Blueprintable)
class UMyGameNPCInterface : public UNPCVisualInterface
{
    GENERATED_BODY()
};

class IMyGameNPCInterface : public INPCVisualInterface
{
    GENERATED_BODY()
    
public:
    // Add game-specific methods
    UFUNCTION(BlueprintNativeEvent)
    void OnCombatStarted(AActor* Enemy);
    
    UFUNCTION(BlueprintNativeEvent)
    void OnQuestUpdated(FName QuestId, int32 NewStage);
};
```

### 4. Custom Schedule Conditions

Add new condition types in `FNPCScheduleEntry`:

```cpp
USTRUCT(BlueprintType)
struct FNPCScheduleEntry
{
    // Existing conditions
    FGameplayTagContainer RequiredTags;
    FGameplayTagContainer BlockingTags;
    TArray<int32> ValidSeasons;
    TArray<int32> ValidDaysOfWeek;
    
    // Add custom conditions
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName RequiredQuestStage;
    
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 MinPlayerRelationship;
};
```

---

## Adding New Features

### Example: Adding NPC Relationships

**Step 1: Add data to FNPCRecord**

```cpp
// NPCExistenceTypes.h
USTRUCT(BlueprintType)
struct FNPCRecord
{
    // ... existing fields
    
    /** Relationship values with other NPCs */
    UPROPERTY()
    TMap<FGuid, int32> Relationships;
    
    /** Relationship with player */
    UPROPERTY()
    int32 PlayerRelationship = 0;
};
```

**Step 2: Add API to subsystem**

```cpp
// NPCExistenceSubsystem.h
UFUNCTION(BlueprintCallable, Category = "NPC|Relationships")
void SetNPCRelationship(const FGuid& NPCId, const FGuid& OtherNPCId, int32 Value);

UFUNCTION(BlueprintCallable, Category = "NPC|Relationships")
int32 GetNPCRelationship(const FGuid& NPCId, const FGuid& OtherNPCId) const;

UFUNCTION(BlueprintCallable, Category = "NPC|Relationships")
void ModifyPlayerRelationship(const FGuid& NPCId, int32 Delta);
```

**Step 3: Implement**

```cpp
// NPCExistenceSubsystem.cpp
void UNPCExistenceSubsystem::SetNPCRelationship(const FGuid& NPCId, const FGuid& OtherNPCId, int32 Value)
{
    if (FNPCRecord* Record = GetNPCRecordMutable(NPCId))
    {
        Record->Relationships.Add(OtherNPCId, Value);
        OnNPCStateChanged.Broadcast(NPCId, *Record);
    }
}
```

**Step 4: Use in schedule conditions**

```cpp
bool UNPCScheduleAsset::AreConditionsMet(...) const
{
    // Check relationship requirement
    if (Entry.MinPlayerRelationship > 0)
    {
        const FNPCRecord* Record = ExistenceSubsystem->GetNPCRecord(NPCId);
        if (!Record || Record->PlayerRelationship < Entry.MinPlayerRelationship)
        {
            return false;
        }
    }
    return true;
}
```

---

## Integration Patterns

### Pattern 1: Quest System Integration

```cpp
// In your quest system
void UQuestManager::OnQuestStageChanged(FName QuestId, int32 NewStage)
{
    // Notify NPC system to replan affected NPCs
    if (UNPCExistenceSubsystem* Existence = GetWorld()->GetSubsystem<UNPCExistenceSubsystem>())
    {
        Existence->NotifyQuestStageChanged(QuestId);
    }
}
```

### Pattern 2: Dialogue System Integration

```cpp
// In your dialogue component
void UDialogueComponent::StartDialogue(AActor* NPCActor)
{
    // Pause time during dialogue
    if (UGameClockSubsystem* Clock = GetWorld()->GetSubsystem<UGameClockSubsystem>())
    {
        Clock->PauseTime(TEXT("Dialogue"));
    }
    
    // Notify NPC
    if (INPCVisualInterface* NPCInterface = Cast<INPCVisualInterface>(NPCActor))
    {
        INPCVisualInterface::Execute_OnInteractionStarted(NPCActor, GetOwner());
    }
}

void UDialogueComponent::EndDialogue()
{
    if (UGameClockSubsystem* Clock = GetWorld()->GetSubsystem<UGameClockSubsystem>())
    {
        Clock->ResumeTime(TEXT("Dialogue"));
    }
}
```

### Pattern 3: Save/Load Integration

```cpp
// In your save game
USTRUCT()
struct FNPCSaveData
{
    GENERATED_BODY()
    
    UPROPERTY()
    TArray<FNPCRecord> NPCRecords;
    
    UPROPERTY()
    FGameDateTime GameTime;
    
    UPROPERTY()
    double TotalGameTimeSeconds;
};

// Saving
void USaveManager::SaveGame()
{
    FNPCSaveData Data;
    
    if (UNPCExistenceSubsystem* Existence = GetWorld()->GetSubsystem<UNPCExistenceSubsystem>())
    {
        Data.NPCRecords = Existence->GetAllRecordsForSave();
    }
    
    if (UGameClockSubsystem* Clock = GetWorld()->GetSubsystem<UGameClockSubsystem>())
    {
        Clock->GetStateForSave(Data.GameTime, Data.TotalGameTimeSeconds);
    }
}

// Loading
void USaveManager::LoadGame(const FNPCSaveData& Data)
{
    if (UGameClockSubsystem* Clock = GetWorld()->GetSubsystem<UGameClockSubsystem>())
    {
        Clock->LoadStateFromSave(Data.GameTime, Data.TotalGameTimeSeconds);
    }
    
    if (UNPCExistenceSubsystem* Existence = GetWorld()->GetSubsystem<UNPCExistenceSubsystem>())
    {
        Existence->LoadRecordsFromSave(Data.NPCRecords);
    }
}
```

---

## Shipping as a Reusable Plugin

### Step 1: Clean Up Project-Specific Code

Ensure no project-specific includes in the plugin:

```cpp
// BAD - Don't do this in plugin code
#include "MyGame/MyGameTypes.h"

// GOOD - Use interfaces and settings
#include "NPCFramework/Settings/NPCFrameworkSettings.h"
```

### Step 2: Configure Plugin Descriptor

**NPCFramework.uplugin:**

```json
{
    "FileVersion": 3,
    "Version": 1,
    "VersionName": "1.0.0",
    "FriendlyName": "NPC Framework",
    "Description": "Schedule-driven NPC existence and visual management system.",
    "Category": "Gameplay",
    "CreatedBy": "Your Name",
    "CreatedByURL": "https://yourwebsite.com",
    "DocsURL": "https://docs.yourwebsite.com/npc-framework",
    "MarketplaceURL": "",
    "SupportURL": "https://support.yourwebsite.com",
    "EnabledByDefault": true,
    "CanContainContent": true,
    "IsBetaVersion": false,
    "IsExperimentalVersion": false,
    "Installed": false,
    "Modules": [
        {
            "Name": "NPCFramework",
            "Type": "Runtime",
            "LoadingPhase": "Default"
        },
        {
            "Name": "NPCFrameworkEditor",
            "Type": "Editor",
            "LoadingPhase": "Default"
        }
    ]
}
```

### Step 3: Create Settings Class

```cpp
// NPCFrameworkSettings.h
UCLASS(config=Game, defaultconfig)
class NPCFRAMEWORK_API UNPCFrameworkSettings : public UDeveloperSettings
{
    GENERATED_BODY()
    
public:
    /** Directories to scan for NPC definitions */
    UPROPERTY(config, EditAnywhere, Category = "Asset Discovery")
    TArray<FDirectoryPath> NPCDefinitionDirectories;
    
    /** Default time scale */
    UPROPERTY(config, EditAnywhere, Category = "Time")
    float DefaultTimeScale = 1.0f;
    
    /** Existence tier configuration */
    UPROPERTY(config, EditAnywhere, Category = "Existence")
    FNPCExistenceTierConfig ExistenceTierConfig;
    
    /** Visual spawn/despawn distances */
    UPROPERTY(config, EditAnywhere, Category = "Visuals")
    FNPCVisualDistanceConfig DefaultVisualDistances;
    
    // UDeveloperSettings interface
    virtual FName GetCategoryName() const override { return TEXT("Plugins"); }
    virtual FName GetSectionName() const override { return TEXT("NPC Framework"); }
};
```

### Step 4: Package for Distribution

**Option A: Copy Plugin Folder**

```bash
# Copy the entire plugin folder to new project
cp -r Plugins/NPCFramework /path/to/NewProject/Plugins/
```

**Option B: Create a .zip Distribution**

```bash
# Create distribution package
cd Plugins/NPCFramework
zip -r NPCFramework_v1.0.0.zip . -x "*.pdb" -x "Intermediate/*" -x "Binaries/*"
```

**Option C: Git Submodule**

```bash
# In new project
cd Plugins
git submodule add https://github.com/yourname/NPCFramework.git
```

### Step 5: Document Integration Steps

Create a README.md in the plugin root:

```markdown
# NPC Framework Integration

## Quick Start

1. Copy `NPCFramework` folder to your project's `Plugins/` directory
2. Regenerate project files
3. Add to your game's Build.cs:
   ```csharp
   PublicDependencyModuleNames.Add("NPCFramework");
   ```
4. Configure Asset Manager in DefaultGame.ini:
   ```ini
   [/Script/Engine.AssetManagerSettings]
   +PrimaryAssetTypesToScan=(PrimaryAssetType="NPCDefinition",...)
   ```
5. Create your first NPC using the Designer Guide!
```

---

## Testing Strategy

### Unit Tests

```cpp
// NPCFrameworkTests.cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNPCScheduleTest, "NPCFramework.Schedule.FindEntry", 
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FNPCScheduleTest::RunTest(const FString& Parameters)
{
    UNPCScheduleAsset* Schedule = NewObject<UNPCScheduleAsset>();
    
    // Add test entries
    FNPCScheduleEntry Entry;
    Entry.StartTimeOfDay = 480;  // 8:00
    Entry.EndTimeOfDay = 1200;   // 20:00
    Entry.SegmentType = ENPCSegmentType::ShopKeeping;
    Schedule->Entries.Add(Entry);
    
    // Test finding entry
    FNPCScheduleEntry FoundEntry;
    bool bFound = Schedule->FindEntryAtTime(600, FGameplayTagContainer(), 0, 0, FoundEntry);
    
    TestTrue("Should find entry at 10:00", bFound);
    TestEqual("Should be ShopKeeping", FoundEntry.SegmentType, ENPCSegmentType::ShopKeeping);
    
    return true;
}
```

### Integration Tests

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNPCExistenceIntegrationTest, "NPCFramework.Integration.TransformEvaluation",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FNPCExistenceIntegrationTest::RunTest(const FString& Parameters)
{
    // Create test world
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    
    // Get subsystems
    UNPCExistenceSubsystem* Existence = TestWorld->GetSubsystem<UNPCExistenceSubsystem>();
    
    // Register test NPC
    UNPCDefinition* TestNPC = CreateTestNPCDefinition();
    Existence->RegisterNPCDefinition(TestNPC);
    
    // Evaluate transform
    FTransform Transform = Existence->EvaluateCurrentTransform(TestNPC->NPCId);
    
    TestTrue("Transform should be valid", !Transform.Equals(FTransform::Identity));
    
    // Cleanup
    TestWorld->DestroyWorld(false);
    
    return true;
}
```

### Blueprint Tests

Create test levels with:
- Multiple anchors
- Test NPCs with various schedules
- Time skip buttons
- Debug visualization

---

## Performance Considerations

### Event Heap Efficiency

```cpp
// O(log n) insertion and removal
EventHeap.HeapPush(Event, FNPCEventHeapPredicate());
EventHeap.HeapPop(Event, FNPCEventHeapPredicate());

// Process only events that have occurred
while (EventHeap.Num() > 0 && EventHeap[0].Time <= CurrentTime)
{
    // Process event
}
```

### Spatial Query Optimization

For large NPC counts, consider adding spatial hashing:

```cpp
// Simple grid-based spatial hash
TMap<FIntVector, TArray<FGuid>> SpatialHash;

FIntVector GetCellForLocation(const FVector& Location) const
{
    const float CellSize = 1000.0f;
    return FIntVector(
        FMath::FloorToInt(Location.X / CellSize),
        FMath::FloorToInt(Location.Y / CellSize),
        FMath::FloorToInt(Location.Z / CellSize)
    );
}
```

### Visual Spawning Budget

```cpp
// Limit spawns per frame
const int32 MaxSpawnsPerFrame = 3;
int32 SpawnsThisFrame = 0;

for (const FGuid& NPCId : NPCsToSpawn)
{
    if (SpawnsThisFrame >= MaxSpawnsPerFrame)
    {
        break; // Continue next frame
    }
    
    SpawnVisualForNPC(NPCId);
    SpawnsThisFrame++;
}
```

---

## Troubleshooting

### Common Issues

| Issue | Cause | Solution |
|-------|-------|----------|
| NPCs not spawning | Asset Manager not configured | Add PrimaryAssetTypesToScan to DefaultGame.ini |
| Schedule not updating | Clock paused | Check `GetPauseReasonCount()` |
| Wrong position | Anchor not registered | Ensure anchor BeginPlay runs before NPC registration |
| Interface events not firing | Interface not implemented | Add interface in Blueprint Class Settings |

### Debug Commands

```cpp
// Add to your game's cheat manager
UFUNCTION(Exec)
void DebugNPCSchedule(FString NPCName)
{
    // Find NPC and print schedule
}

UFUNCTION(Exec)
void DebugTimeSkip(int32 Minutes)
{
    if (UGameClockSubsystem* Clock = GetWorld()->GetSubsystem<UGameClockSubsystem>())
    {
        Clock->AdvanceTime(Minutes);
    }
}

UFUNCTION(Exec)
void DebugNPCCount()
{
    if (UNPCExistenceSubsystem* Existence = GetWorld()->GetSubsystem<UNPCExistenceSubsystem>())
    {
        UE_LOG(LogTemp, Log, TEXT("Registered NPCs: %d"), Existence->GetNPCCount());
        UE_LOG(LogTemp, Log, TEXT("Pending Events: %d"), Existence->GetPendingEventCount());
    }
}
```

### Logging

```cpp
// Enable verbose logging
DEFINE_LOG_CATEGORY_STATIC(LogNPCFramework, Log, All);

// Use throughout the plugin
UE_LOG(LogNPCFramework, Verbose, TEXT("NPC %s transitioning to segment %d"), 
    *NPCId.ToString(), NewSegmentIndex);
```

---

## Version History

| Version | Changes |
|---------|---------|
| 1.0.0 | Initial release with Clock, Existence, and Visual foundations |
| 1.1.0 | (Planned) Full Visual Subsystem implementation |
| 1.2.0 | (Planned) Relationship system |
| 2.0.0 | (Planned) Multiplayer support |

---

## Contributing

1. Fork the repository
2. Create a feature branch
3. Write tests for new features
4. Submit a pull request

---

*Happy coding! May your NPCs always know where they're supposed to be.* 🎮
