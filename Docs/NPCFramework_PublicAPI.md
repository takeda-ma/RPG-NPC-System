# NPCFramework Public API Reference

## Overview

This document describes the public API surface of the NPCFramework plugin. These are the classes, functions, and interfaces that your game project should use to integrate with the NPC system.

---

## 1. Time System API

### INPCTimeSource Interface

The abstraction layer for time providers. Implement this interface to inject your own time system.

```cpp
// Get the interface from your game's time system
class UMyGameTimeSubsystem : public UWorldSubsystem, public INPCTimeSource
{
    // Implement all interface methods
};
```

#### Methods

| Method | Return Type | Description |
|--------|-------------|-------------|
| `GetGameTimeSeconds()` | `double` | Total elapsed game time in seconds |
| `GetTimeOfDayNormalized()` | `float` | Current time as 0.0-1.0 (midnight to midnight) |
| `GetCurrentMinute()` | `int32` | Current minute of day (0-1439) |
| `GetCurrentHour()` | `int32` | Current hour (0-23) |
| `GetCurrentDay()` | `int32` | Current day number |
| `GetCurrentSeason()` | `int32` | Current season (0-3 typically) |
| `IsPaused()` | `bool` | Whether time is currently paused |
| `GetTimeScale()` | `float` | Current time multiplier |

#### Events

| Event | Parameters | Description |
|-------|------------|-------------|
| `OnMinuteChanged()` | `int32 NewMinute` | Fired when minute changes |
| `OnHourChanged()` | `int32 NewHour` | Fired when hour changes |
| `OnDayChanged()` | `int32 NewDay, int32 NewSeason` | Fired when day changes |
| `OnSeasonChanged()` | `int32 NewSeason` | Fired when season changes |

---

### UGameClockSubsystem

The default time implementation. Use this if you don't have your own time system.

#### Configuration Properties

```cpp
UPROPERTY(EditAnywhere, Category="Time")
float TimeScale = 1.0f;  // Game minutes per real second

UPROPERTY(EditAnywhere, Category="Time")
int32 MinutesPerDay = 1440;  // 24 * 60

UPROPERTY(EditAnywhere, Category="Time")
int32 DaysPerSeason = 28;

UPROPERTY(EditAnywhere, Category="Time")
int32 SeasonsPerYear = 4;
```

#### Public Methods

| Method | Parameters | Description |
|--------|------------|-------------|
| `PauseTime()` | `FName Reason` | Pause time with a reason tag |
| `ResumeTime()` | `FName Reason` | Resume time, removing reason |
| `AdvanceTime()` | `int32 Minutes` | Add minutes to current time |
| `SkipToTime()` | `int32 TargetMinute` | Jump to specific time of day |
| `SkipToNextDay()` | - | Advance to next day morning |
| `SetTimeScale()` | `float NewScale` | Change time speed |

#### Usage Example

```cpp
// Get the subsystem
UGameClockSubsystem* Clock = GetWorld()->GetSubsystem<UGameClockSubsystem>();

// Pause during dialogue
Clock->PauseTime(TEXT("Dialogue"));

// Resume after dialogue
Clock->ResumeTime(TEXT("Dialogue"));

// Skip to next morning (sleep)
Clock->SkipToNextDay();

// Subscribe to hour changes
Clock->OnHourChanged().AddUObject(this, &AMyActor::HandleHourChanged);
```

---

## 2. Existence System API

### UNPCExistenceSubsystem

The core subsystem managing NPC existence, schedules, and transforms.

#### Transform Evaluation

```cpp
// Get NPC transform at current time
UFUNCTION(BlueprintCallable, Category="NPC")
FTransform EvaluateTransformAtTime(const FGuid& NPCId, double GameTime) const;
```

**Usage:**
```cpp
UNPCExistenceSubsystem* Existence = GetWorld()->GetSubsystem<UNPCExistenceSubsystem>();
double Now = TimeSource->GetGameTimeSeconds();
FTransform NPCTransform = Existence->EvaluateTransformAtTime(NPCId, Now);
```

#### Definition Access

```cpp
// Get NPC definition asset
UFUNCTION(BlueprintCallable, Category="NPC")
UNPCDefinition* GetNPCDefinition(const FGuid& NPCId) const;

// Get all loaded NPC IDs
UFUNCTION(BlueprintCallable, Category="NPC")
TArray<FGuid> GetAllNPCIds() const;
```

#### State Management

```cpp
// Get a state flag value
UFUNCTION(BlueprintCallable, Category="NPC")
bool GetNPCStateFlag(const FGuid& NPCId, FName FlagName, int32& OutValue) const;

// Set a state flag value
UFUNCTION(BlueprintCallable, Category="NPC")
void SetNPCStateFlag(const FGuid& NPCId, FName FlagName, int32 Value);

// Invalidate NPC's current plan (forces recomputation)
UFUNCTION(BlueprintCallable, Category="NPC")
void InvalidatePlanForNPC(const FGuid& NPCId);

// Notify that a quest stage changed (invalidates affected NPCs)
UFUNCTION(BlueprintCallable, Category="NPC")
void NotifyQuestStageChanged(FName QuestId);
```

#### Spatial Queries

```cpp
// Get NPCs within radius of a point
UFUNCTION(BlueprintCallable, Category="NPC")
TArray<FGuid> GetNPCsInRadius(FVector Location, float Radius) const;

// Get NPCs in a specific district
UFUNCTION(BlueprintCallable, Category="NPC")
TArray<FGuid> GetNPCsInDistrict(FName DistrictId) const;

// Get the nearest NPC to a location
UFUNCTION(BlueprintCallable, Category="NPC")
bool GetNearestNPC(FVector Location, float MaxRadius, FGuid& OutNPCId) const;
```

#### Save/Load

```cpp
// Get all records for saving
UFUNCTION(BlueprintCallable, Category="NPC|Save")
TArray<FNPCRecord> GetAllRecordsForSave() const;

// Load records from save data
UFUNCTION(BlueprintCallable, Category="NPC|Save")
void LoadRecordsFromSave(const TArray<FNPCRecord>& Records);
```

**Save Integration Example:**
```cpp
// In your save game class
UPROPERTY(SaveGame)
TArray<FNPCRecord> NPCRecords;

// Saving
void UMySaveGame::CaptureNPCState(UWorld* World)
{
    UNPCExistenceSubsystem* Existence = World->GetSubsystem<UNPCExistenceSubsystem>();
    NPCRecords = Existence->GetAllRecordsForSave();
}

// Loading
void UMySaveGame::RestoreNPCState(UWorld* World)
{
    UNPCExistenceSubsystem* Existence = World->GetSubsystem<UNPCExistenceSubsystem>();
    Existence->LoadRecordsFromSave(NPCRecords);
}
```

---

## 3. Visual System API

### UNPCVisualSubsystem

Manages visual representation spawning, pooling, and tier transitions.

#### Tier Control

```cpp
// Ensure NPC has at least the specified visual tier
UFUNCTION(BlueprintCallable, Category="NPC|Visual")
void EnsureVisualTier(const FGuid& NPCId, ENPCVisualTier Tier);

// Release visual representation (demote to V0)
UFUNCTION(BlueprintCallable, Category="NPC|Visual")
void ReleaseVisual(const FGuid& NPCId);

// Get current visual tier
UFUNCTION(BlueprintCallable, Category="NPC|Visual")
ENPCVisualTier GetCurrentTier(const FGuid& NPCId) const;
```

#### Actor Access

```cpp
// Get the visual actor for an NPC (may be null if V0)
UFUNCTION(BlueprintCallable, Category="NPC|Visual")
AActor* GetVisualActor(const FGuid& NPCId) const;

// Get all currently active visual actors
UFUNCTION(BlueprintCallable, Category="NPC|Visual")
TArray<AActor*> GetAllActiveVisuals() const;
```

#### Interaction

```cpp
// Called when player initiates interaction with NPC
UFUNCTION(BlueprintCallable, Category="NPC|Visual")
void OnPlayerInteract(const FGuid& NPCId);

// Called when interaction ends
UFUNCTION(BlueprintCallable, Category="NPC|Visual")
void OnInteractionEnded(const FGuid& NPCId);
```

**Usage Example:**
```cpp
// When player presses interact button near an NPC
void AMyPlayerController::OnInteractPressed()
{
    UNPCVisualSubsystem* Visuals = GetWorld()->GetSubsystem<UNPCVisualSubsystem>();
    
    // Find nearest NPC
    FGuid NearestNPC;
    if (ExistenceSubsystem->GetNearestNPC(PlayerLocation, 200.0f, NearestNPC))
    {
        // Promote to V3 for conversation
        Visuals->OnPlayerInteract(NearestNPC);
        
        // Get the actor to start dialogue
        AActor* NPCActor = Visuals->GetVisualActor(NearestNPC);
        if (INPCTalkable* Talkable = Cast<INPCTalkable>(NPCActor))
        {
            Talkable->StartDialogue(this);
        }
    }
}
```

---

## 4. Data Assets API

### UNPCDefinition

Primary data asset defining an NPC's identity and data references.

#### Properties

| Property | Type | Description |
|----------|------|-------------|
| `NPCId` | `FGuid` | Unique identifier |
| `DisplayName` | `FText` | Localized display name |
| `NPCTag` | `FName` | Tag for grouping/filtering |
| `DialogueHandle` | `FDataTableRowHandle` | Reference to dialogue data |
| `QuestHandle` | `FDataTableRowHandle` | Reference to quest data |
| `ShopAsset` | `TSoftObjectPtr<UDataAsset>` | Reference to shop data |
| `ScheduleAsset` | `TSoftObjectPtr<UNPCScheduleAsset>` | Schedule reference |
| `HomeAnchorId` | `FName` | Home location anchor |
| `WorkAnchorId` | `FName` | Work location anchor |
| `VisualArchetypeId` | `FName` | Visual mapping reference |

---

### UNPCScheduleAsset

Defines daily schedule entries for an NPC.

#### Properties

```cpp
UPROPERTY(EditAnywhere, Category="Schedule")
TArray<FNPCScheduleEntry> DailySchedule;
```

#### FNPCScheduleEntry Structure

| Field | Type | Description |
|-------|------|-------------|
| `StartMinute` | `int32` | Start time (0-1439) |
| `EndMinute` | `int32` | End time (0-1439) |
| `ActivityType` | `ENPCSegmentType` | Type of activity |
| `AnchorId` | `FName` | Location anchor |
| `RouteId` | `FName` | Route to follow (if walking) |
| `MovementSpeed` | `float` | Movement speed in cm/s |
| `RequiredQuestFlags` | `TArray<FName>` | Quest conditions |
| `ValidSeasons` | `TArray<int32>` | Season restrictions |

---

### UNPCVisualArchetype

Maps visual assets to tier levels.

#### Properties

| Property | Type | Description |
|----------|------|-------------|
| `ArchetypeId` | `FName` | Unique archetype identifier |
| `ProxyMesh` | `TSoftObjectPtr<USkeletalMesh>` | V1 tier mesh |
| `ProxyAnimBP` | `TSubclassOf<UAnimInstance>` | V1 animation |
| `InteractiveMesh` | `TSoftObjectPtr<USkeletalMesh>` | V2 tier mesh |
| `InteractiveAnimBP` | `TSubclassOf<UAnimInstance>` | V2 animation |
| `InteractiveActorClass` | `TSubclassOf<AActor>` | V2 actor class |
| `HighFidelityActorClass` | `TSubclassOf<AActor>` | V3 actor class |
| `V1PromoteDistance` | `float` | Distance to promote to V1 |
| `V1DemoteDistance` | `float` | Distance to demote from V1 |
| `V2PromoteDistance` | `float` | Distance to promote to V2 |
| `V2DemoteDistance` | `float` | Distance to demote from V2 |

---

## 5. Interfaces API

### INPCTalkable

Interface for actors that can be talked to.

```cpp
UINTERFACE(MinimalAPI, Blueprintable)
class UNPCTalkable : public UInterface { GENERATED_BODY() };

class NPCFRAMEWORK_API INPCTalkable
{
    GENERATED_BODY()
public:
    // Check if NPC can currently be talked to
    virtual bool CanTalk() const = 0;
    
    // Start dialogue with player
    virtual void StartDialogue(APlayerController* Player) = 0;
    
    // End current dialogue
    virtual void EndDialogue() = 0;
    
    // Get the NPC's unique ID
    virtual FGuid GetNPCId() const = 0;
};
```

---

### INPCTimeSource

Interface for time providers (see Time System API above).

---

### INPCQuestProvider

Interface for quest system integration. Implement in your game.

```cpp
class NPCFRAMEWORK_API INPCQuestProvider
{
    GENERATED_BODY()
public:
    // Get current stage of a quest
    virtual int32 GetQuestStage(FName QuestId) const = 0;
    
    // Check if a quest flag is set
    virtual bool IsQuestFlagSet(FName FlagName) const = 0;
    
    // Get all active quest IDs
    virtual TArray<FName> GetActiveQuestIds() const = 0;
};
```

---

### INPCDialogueProvider

Interface for dialogue system integration. Implement in your game.

```cpp
class NPCFRAMEWORK_API INPCDialogueProvider
{
    GENERATED_BODY()
public:
    // Start dialogue for an NPC
    virtual void StartDialogueForNPC(const FGuid& NPCId, APlayerController* Player) = 0;
    
    // Check if NPC has dialogue available
    virtual bool HasDialogueAvailable(const FGuid& NPCId) const = 0;
};
```

---

### INPCShopProvider

Interface for shop system integration. Implement in your game.

```cpp
class NPCFRAMEWORK_API INPCShopProvider
{
    GENERATED_BODY()
public:
    // Open shop UI for an NPC
    virtual void OpenShopForNPC(const FGuid& NPCId, APlayerController* Player) = 0;
    
    // Check if shop is currently open
    virtual bool IsShopOpen(const FGuid& NPCId) const = 0;
};
```

---

## 6. Settings API

### UNPCFrameworkSettings

Plugin configuration via Project Settings.

```cpp
UCLASS(config=Game, defaultconfig)
class NPCFRAMEWORK_API UNPCFrameworkSettings : public UDeveloperSettings
{
    GENERATED_BODY()
public:
    // Custom time source class (if not using built-in)
    UPROPERTY(Config, EditAnywhere, Category="Time")
    TSubclassOf<UObject> CustomTimeSourceClass;
    
    // Use built-in GameClockSubsystem
    UPROPERTY(Config, EditAnywhere, Category="Time")
    bool bUseBuiltInGameClock = true;
    
    // Default time scale
    UPROPERTY(Config, EditAnywhere, Category="Time")
    float DefaultTimeScale = 1.0f;
    
    // Starting hour of day
    UPROPERTY(Config, EditAnywhere, Category="Time")
    int32 StartingHour = 6;
    
    // Pool sizes
    UPROPERTY(Config, EditAnywhere, Category="Visuals")
    int32 ProxyPoolSize = 50;
    
    UPROPERTY(Config, EditAnywhere, Category="Visuals")
    int32 InteractivePoolSize = 20;
    
    UPROPERTY(Config, EditAnywhere, Category="Visuals")
    int32 HighFidelityPoolSize = 5;
    
    // Spatial hash cell size
    UPROPERTY(Config, EditAnywhere, Category="Existence")
    int32 SpatialCellSize = 1000;
    
    // Tier evaluation frequency (seconds)
    UPROPERTY(Config, EditAnywhere, Category="Visuals")
    float TierEvaluationInterval = 0.5f;
};
```

**Accessing Settings:**
```cpp
const UNPCFrameworkSettings* Settings = GetDefault<UNPCFrameworkSettings>();
int32 PoolSize = Settings->ProxyPoolSize;
```

---

## 7. Blueprint Integration

All major classes are `BlueprintType` and key functions are `BlueprintCallable`. You can:

1. **Create NPC Definitions in Editor** - Right-click in Content Browser → Miscellaneous → Data Asset → NPCDefinition

2. **Query NPCs from Blueprint:**
```
Get NPC Existence Subsystem → Evaluate Transform At Time
Get NPC Visual Subsystem → Ensure Visual Tier
```

3. **Subscribe to Time Events:**
```
Get Game Clock Subsystem → Bind Event to On Hour Changed
```

4. **Implement Interfaces in Blueprint:**
- Create a Blueprint implementing `INPCTalkable`
- Override `CanTalk`, `StartDialogue`, `EndDialogue`, `GetNPCId`

---

## 8. Common Integration Patterns

### Pattern 1: Basic NPC Interaction

```cpp
void AMyPlayerController::TryInteractWithNPC()
{
    UNPCExistenceSubsystem* Existence = GetWorld()->GetSubsystem<UNPCExistenceSubsystem>();
    UNPCVisualSubsystem* Visuals = GetWorld()->GetSubsystem<UNPCVisualSubsystem>();
    
    FVector PlayerLoc = GetPawn()->GetActorLocation();
    FGuid NearestNPC;
    
    if (Existence->GetNearestNPC(PlayerLoc, 200.0f, NearestNPC))
    {
        // Promote to interactive tier
        Visuals->EnsureVisualTier(NearestNPC, ENPCVisualTier::V2_Interactive);
        
        // Get actor and start dialogue
        if (AActor* NPCActor = Visuals->GetVisualActor(NearestNPC))
        {
            if (INPCTalkable* Talkable = Cast<INPCTalkable>(NPCActor))
            {
                if (Talkable->CanTalk())
                {
                    Talkable->StartDialogue(this);
                }
            }
        }
    }
}
```

### Pattern 2: Quest State Integration

```cpp
// In your quest manager
void UMyQuestManager::CompleteQuestStage(FName QuestId, int32 NewStage)
{
    // Update your quest data...
    
    // Notify NPC system to recompute affected schedules
    UNPCExistenceSubsystem* Existence = GetWorld()->GetSubsystem<UNPCExistenceSubsystem>();
    Existence->NotifyQuestStageChanged(QuestId);
}
```

### Pattern 3: Custom Time Source Injection

```cpp
// In your game instance or world settings
void AMyGameMode::BeginPlay()
{
    Super::BeginPlay();
    
    // Get the existence subsystem
    UNPCExistenceSubsystem* Existence = GetWorld()->GetSubsystem<UNPCExistenceSubsystem>();
    
    // Inject your custom time source
    UMyTimeSubsystem* MyTime = GetWorld()->GetSubsystem<UMyTimeSubsystem>();
    Existence->SetTimeSource(MyTime);
}
```

### Pattern 4: Save/Load Integration

```cpp
void UMySaveGameSubsystem::SaveGame()
{
    UMySaveGame* SaveGame = NewObject<UMySaveGame>();
    
    // Save NPC state
    UNPCExistenceSubsystem* Existence = GetWorld()->GetSubsystem<UNPCExistenceSubsystem>();
    SaveGame->NPCRecords = Existence->GetAllRecordsForSave();
    
    // Save time state
    UGameClockSubsystem* Clock = GetWorld()->GetSubsystem<UGameClockSubsystem>();
    SaveGame->GameDay = Clock->GetCurrentDay();
    SaveGame->GameMinute = Clock->GetCurrentMinute();
    SaveGame->GameSeason = Clock->GetCurrentSeason();
    
    // Write to disk...
}

void UMySaveGameSubsystem::LoadGame(UMySaveGame* SaveGame)
{
    // Restore NPC state
    UNPCExistenceSubsystem* Existence = GetWorld()->GetSubsystem<UNPCExistenceSubsystem>();
    Existence->LoadRecordsFromSave(SaveGame->NPCRecords);
    
    // Restore time state
    UGameClockSubsystem* Clock = GetWorld()->GetSubsystem<UGameClockSubsystem>();
    Clock->SetTimeState(SaveGame->GameDay, SaveGame->GameMinute, SaveGame->GameSeason);
}
```

