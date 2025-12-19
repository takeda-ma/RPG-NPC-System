# NPCFramework Implementation Plan

## Executive Summary

This document outlines the implementation plan for a **Talkable NPC System** for Unreal Engine 5.6, designed to support **500-1000 NPCs** with:
- Stable identifiers and data-driven lookups (Dialogue/Quest/Shop)
- Event-driven schedule updates (no per-second ticking)
- Tiered visual spawning with pooling (skeletal NPCs, not HISM)
- Flexible time system (injectable or standalone)
- GAS isolation (no forced ASC changes)
- Reusable plugin architecture

---

## Architecture Overview

```
┌─────────────────────────────────────────────────────────────────────┐
│                         Main Game Project                           │
│  ┌─────────────────┐  ┌─────────────────┐  ┌─────────────────────┐ │
│  │ Quest System    │  │ Dialogue System │  │ Shop System         │ │
│  │ (DataTables)    │  │ (DataTables)    │  │ (DataAssets)        │ │
│  └────────┬────────┘  └────────┬────────┘  └──────────┬──────────┘ │
│           │                    │                      │            │
│           └────────────────────┼──────────────────────┘            │
│                                │                                    │
│                    ┌───────────▼───────────┐                       │
│                    │  INPCTimeSource       │ (Optional injection)  │
│                    │  INPCQuestProvider    │                       │
│                    │  INPCDialogueProvider │                       │
│                    └───────────┬───────────┘                       │
└────────────────────────────────┼────────────────────────────────────┘
                                 │
┌────────────────────────────────▼────────────────────────────────────┐
│                      NPCFramework Plugin                            │
│  ┌─────────────────────────────────────────────────────────────┐   │
│  │                    Time Module                               │   │
│  │  ┌─────────────────────┐  ┌─────────────────────────────┐   │   │
│  │  │ UGameClockSubsystem │  │ INPCTimeSource Interface    │   │   │
│  │  │ (Default impl)      │◄─┤ (Abstraction layer)         │   │   │
│  │  └─────────────────────┘  └─────────────────────────────┘   │   │
│  └─────────────────────────────────────────────────────────────┘   │
│                                                                     │
│  ┌─────────────────────────────────────────────────────────────┐   │
│  │                  Existence Module                            │   │
│  │  ┌─────────────────────┐  ┌─────────────────────────────┐   │   │
│  │  │UNPCExistenceSubsys  │  │ FNPCRecord, FNPCPlan        │   │   │
│  │  │ - Event Heap        │  │ UNPCDefinition              │   │   │
│  │  │ - Spatial Hash      │  │ UNPCScheduleAsset           │   │   │
│  │  │ - Transform Eval    │  │ ANPCAnchorActor             │   │   │
│  │  └─────────────────────┘  └─────────────────────────────┘   │   │
│  └─────────────────────────────────────────────────────────────┘   │
│                                                                     │
│  ┌─────────────────────────────────────────────────────────────┐   │
│  │                   Visuals Module                             │   │
│  │  ┌─────────────────────┐  ┌─────────────────────────────┐   │   │
│  │  │UNPCVisualSubsystem  │  │ AProxyNPC (V1)              │   │   │
│  │  │ - Actor Pools       │  │ AInteractiveNPC (V2)        │   │   │
│  │  │ - Tier Promotion    │  │ AHighFidelityNPC (V3)       │   │   │
│  │  │ - Hysteresis        │  │ UNPCVisualArchetype         │   │   │
│  │  └─────────────────────┘  └─────────────────────────────┘   │   │
│  └─────────────────────────────────────────────────────────────┘   │
│                                                                     │
│  ┌─────────────────────────────────────────────────────────────┐   │
│  │                 Components Module                            │   │
│  │  ┌─────────────────┐ ┌─────────────────┐ ┌───────────────┐  │   │
│  │  │UNPCDialogueComp │ │ UNPCShopComp    │ │ UNPCQuestComp │  │   │
│  │  └─────────────────┘ └─────────────────┘ └───────────────┘  │   │
│  └─────────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────────┘
```

---

## Phase 0: GameClock System (Foundation)

### 0.1 Design Goals
- Stardew Valley / Harvest Moon style day cycle
- Event-driven boundaries (minute/hour/day/season changes)
- Pausable (menus, dialogue, cutscenes)
- Time skipping (sleep, fast travel)
- Action-based time costs
- **Injectable**: Main project can provide its own time source

### 0.2 Time Source Abstraction

```cpp
// INPCTimeSource.h - Interface for time providers
UINTERFACE(MinimalAPI, Blueprintable)
class UNPCTimeSource : public UInterface
{
    GENERATED_BODY()
};

class NPCFRAMEWORK_API INPCTimeSource
{
    GENERATED_BODY()
public:
    // Core time queries
    virtual double GetGameTimeSeconds() const = 0;
    virtual float GetTimeOfDayNormalized() const = 0;  // 0.0 - 1.0
    virtual int32 GetCurrentMinute() const = 0;        // 0 - 1439
    virtual int32 GetCurrentHour() const = 0;          // 0 - 23
    virtual int32 GetCurrentDay() const = 0;
    virtual int32 GetCurrentSeason() const = 0;        // 0-3 or custom
    
    // Time control
    virtual bool IsPaused() const = 0;
    virtual float GetTimeScale() const = 0;
    
    // Event delegates (for subscription)
    virtual FOnMinuteChanged& OnMinuteChanged() = 0;
    virtual FOnHourChanged& OnHourChanged() = 0;
    virtual FOnDayChanged& OnDayChanged() = 0;
    virtual FOnSeasonChanged& OnSeasonChanged() = 0;
};
```

### 0.3 Default GameClock Implementation

```cpp
// UGameClockSubsystem.h - Default time provider
UCLASS()
class NPCFRAMEWORK_API UGameClockSubsystem : public UWorldSubsystem, public INPCTimeSource
{
    GENERATED_BODY()
    
public:
    // Configuration
    UPROPERTY(EditAnywhere, Category="Time")
    float TimeScale = 1.0f;  // Game minutes per real second
    
    UPROPERTY(EditAnywhere, Category="Time")
    int32 MinutesPerDay = 1440;  // 24 * 60
    
    UPROPERTY(EditAnywhere, Category="Time")
    int32 DaysPerSeason = 28;
    
    // State
    int32 CurrentDay = 1;
    int32 CurrentSeason = 0;  // 0=Spring, 1=Summer, 2=Fall, 3=Winter
    int32 CurrentMinute = 360;  // Start at 6:00 AM
    float AccumulatedTime = 0.0f;
    bool bPaused = false;
    TArray<FName> PauseReasons;
    
    // Events
    FOnMinuteChanged OnMinuteChangedDelegate;
    FOnHourChanged OnHourChangedDelegate;
    FOnDayChanged OnDayChangedDelegate;
    FOnSeasonChanged OnSeasonChangedDelegate;
    
    // Time manipulation
    void PauseTime(FName Reason);
    void ResumeTime(FName Reason);
    void AdvanceTime(int32 Minutes);
    void SkipToTime(int32 TargetMinute);
    void SkipToNextDay();
    
    // INPCTimeSource implementation
    virtual double GetGameTimeSeconds() const override;
    virtual float GetTimeOfDayNormalized() const override;
    // ... etc
};
```

### 0.4 Time Source Resolution

```cpp
// NPCFrameworkSettings.h
UCLASS(config=Game, defaultconfig)
class NPCFRAMEWORK_API UNPCFrameworkSettings : public UDeveloperSettings
{
    GENERATED_BODY()
public:
    // If set, use this class as time source instead of built-in GameClockSubsystem
    UPROPERTY(Config, EditAnywhere, Category="Time")
    TSubclassOf<UObject> CustomTimeSourceClass;
    
    // If true, use built-in GameClockSubsystem
    UPROPERTY(Config, EditAnywhere, Category="Time")
    bool bUseBuiltInGameClock = true;
};
```

---

## Phase 1: NPC Existence System

### 1.1 Data Model

#### NPC Definition (Authoring-time Asset)

```cpp
// UNPCDefinition.h
UCLASS(BlueprintType)
class NPCFRAMEWORK_API UNPCDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    // Unique identifier (auto-generated or designer-defined)
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Identity")
    FGuid NPCId;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Identity")
    FText DisplayName;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Identity")
    FName NPCTag;  // For grouping/filtering
    
    // Data lookups
    UPROPERTY(EditAnywhere, Category="Data")
    FDataTableRowHandle DialogueHandle;
    
    UPROPERTY(EditAnywhere, Category="Data")
    FDataTableRowHandle QuestHandle;
    
    UPROPERTY(EditAnywhere, Category="Data")
    TSoftObjectPtr<UDataAsset> ShopAsset;
    
    // Schedule and location
    UPROPERTY(EditAnywhere, Category="Schedule")
    TSoftObjectPtr<UNPCScheduleAsset> ScheduleAsset;
    
    UPROPERTY(EditAnywhere, Category="Location")
    FName HomeAnchorId;
    
    UPROPERTY(EditAnywhere, Category="Location")
    FName WorkAnchorId;
    
    // Visual mapping
    UPROPERTY(EditAnywhere, Category="Visuals")
    FName VisualArchetypeId;
    
    // Primary Asset Type for Asset Manager
    virtual FPrimaryAssetId GetPrimaryAssetId() const override;
};
```

#### NPC Runtime Record (Save/Runtime State)

```cpp
// NPCExistenceTypes.h
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCPlanSegment
{
    GENERATED_BODY()
    
    UPROPERTY()
    ENPCSegmentType SegmentType;  // IdleAtAnchor, WalkRoute, WorkLoop
    
    UPROPERTY()
    FName AnchorId;
    
    UPROPERTY()
    FName RouteId;
    
    UPROPERTY()
    float Speed = 200.0f;
    
    UPROPERTY()
    float Duration;  // In game minutes
    
    UPROPERTY()
    float CumulativeStartTime;  // Minutes from day start
};

USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCPlan
{
    GENERATED_BODY()
    
    UPROPERTY()
    TArray<FNPCPlanSegment> Segments;
    
    UPROPERTY()
    int32 CurrentSegmentIndex = 0;
    
    UPROPERTY()
    double SegmentStartGameTime = 0.0;
};

USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCRecord
{
    GENERATED_BODY()
    
    UPROPERTY(SaveGame)
    FGuid NPCId;
    
    UPROPERTY(SaveGame)
    FName CurrentDistrictId;
    
    UPROPERTY(SaveGame)
    FTransform LastCommittedTransform;
    
    UPROPERTY()
    FNPCPlan CurrentPlan;
    
    UPROPERTY(SaveGame)
    uint32 RandomSeed;
    
    UPROPERTY(SaveGame)
    TMap<FName, int32> StateFlags;  // Quest stage, availability, etc.
    
    UPROPERTY()
    double NextEventTime;  // Cached for heap
    
    UPROPERTY()
    ENPCExistenceTier ExistenceTier = ENPCExistenceTier::E3_Far;
};
```

#### Schedule Asset

```cpp
// UNPCScheduleAsset.h
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCScheduleEntry
{
    GENERATED_BODY()
    
    UPROPERTY(EditAnywhere)
    int32 StartMinute;  // 0-1439
    
    UPROPERTY(EditAnywhere)
    int32 EndMinute;
    
    UPROPERTY(EditAnywhere)
    ENPCSegmentType ActivityType;
    
    UPROPERTY(EditAnywhere)
    FName AnchorId;
    
    UPROPERTY(EditAnywhere)
    FName RouteId;
    
    UPROPERTY(EditAnywhere)
    float MovementSpeed = 200.0f;
    
    // Conditions
    UPROPERTY(EditAnywhere)
    TArray<FName> RequiredQuestFlags;
    
    UPROPERTY(EditAnywhere)
    TArray<int32> ValidSeasons;  // Empty = all seasons
    
    UPROPERTY(EditAnywhere)
    TArray<int32> ValidWeatherTypes;
};

UCLASS(BlueprintType)
class NPCFRAMEWORK_API UNPCScheduleAsset : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="Schedule")
    TArray<FNPCScheduleEntry> DailySchedule;
    
    // Find applicable entry for given time and conditions
    const FNPCScheduleEntry* GetEntryForTime(int32 Minute, int32 Season, 
        const TMap<FName, int32>& QuestFlags) const;
};
```

### 1.2 Existence Subsystem

```cpp
// UNPCExistenceSubsystem.h
UCLASS()
class NPCFRAMEWORK_API UNPCExistenceSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
    
public:
    // === PUBLIC API ===
    
    // Transform evaluation (primary method - no ticking required)
    UFUNCTION(BlueprintCallable, Category="NPC")
    FTransform EvaluateTransformAtTime(const FGuid& NPCId, double GameTime) const;
    
    // Definition access
    UFUNCTION(BlueprintCallable, Category="NPC")
    UNPCDefinition* GetNPCDefinition(const FGuid& NPCId) const;
    
    // State queries
    UFUNCTION(BlueprintCallable, Category="NPC")
    bool GetNPCStateFlag(const FGuid& NPCId, FName FlagName, int32& OutValue) const;
    
    UFUNCTION(BlueprintCallable, Category="NPC")
    void SetNPCStateFlag(const FGuid& NPCId, FName FlagName, int32 Value);
    
    // Spatial queries
    UFUNCTION(BlueprintCallable, Category="NPC")
    TArray<FGuid> GetNPCsInRadius(FVector Location, float Radius) const;
    
    UFUNCTION(BlueprintCallable, Category="NPC")
    TArray<FGuid> GetNPCsInDistrict(FName DistrictId) const;
    
    // Plan invalidation (call when quest/state changes)
    UFUNCTION(BlueprintCallable, Category="NPC")
    void InvalidatePlanForNPC(const FGuid& NPCId);
    
    UFUNCTION(BlueprintCallable, Category="NPC")
    void NotifyQuestStageChanged(FName QuestId);
    
    // Save/Load
    UFUNCTION(BlueprintCallable, Category="NPC|Save")
    TArray<FNPCRecord> GetAllRecordsForSave() const;
    
    UFUNCTION(BlueprintCallable, Category="NPC|Save")
    void LoadRecordsFromSave(const TArray<FNPCRecord>& Records);
    
protected:
    // === INTERNAL ===
    
    // Data storage
    TMap<FGuid, FNPCRecord> NPCRecords;
    TMap<FGuid, TObjectPtr<UNPCDefinition>> NPCDefinitions;
    TMap<FName, FTransform> AnchorRegistry;  // AnchorId -> Transform
    
    // Event heap (min-heap by NextEventTime)
    TArray<FNPCEvent> EventHeap;
    
    // Spatial hash for fast nearby queries
    TMap<FIntVector, TArray<FGuid>> SpatialHash;
    int32 SpatialCellSize = 1000;  // cm
    
    // Time source reference
    TScriptInterface<INPCTimeSource> TimeSource;
    
    // Internal methods
    void ProcessEventHeap();
    void AdvanceNPCToSegment(FNPCRecord& Record, int32 SegmentIndex, double GameTime);
    void RebuildPlanForNPC(FNPCRecord& Record);
    void UpdateSpatialHash(const FGuid& NPCId, const FVector& OldLocation, const FVector& NewLocation);
    FTransform EvaluateSegmentTransform(const FNPCPlanSegment& Segment, double ElapsedTime) const;
    
    // Subsystem lifecycle
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
};
```

### 1.3 Anchor System

```cpp
// ANPCAnchorActor.h
UCLASS(BlueprintType, Blueprintable)
class NPCFRAMEWORK_API ANPCAnchorActor : public AActor
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Anchor")
    FName AnchorId;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Anchor")
    ENPCAnchorType AnchorType;  // Home, Work, Shop, Waypoint, etc.
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Anchor")
    FName DistrictId;
    
    // Optional: multiple positions for variation
    UPROPERTY(EditAnywhere, Category="Anchor")
    TArray<FVector> PositionOffsets;
    
    virtual void BeginPlay() override;
    virtual void EndPlay(EEndPlayReason::Type Reason) override;
};
```

### 1.4 Route System

```cpp
// UNPCRouteAsset.h
USTRUCT(BlueprintType)
struct NPCFRAMEWORK_API FNPCRouteWaypoint
{
    GENERATED_BODY()
    
    UPROPERTY(EditAnywhere)
    FVector Position;
    
    UPROPERTY(EditAnywhere)
    float CumulativeDistance;  // From route start
    
    UPROPERTY(EditAnywhere)
    float WaitTime = 0.0f;  // Optional pause at waypoint
};

UCLASS(BlueprintType)
class NPCFRAMEWORK_API UNPCRouteAsset : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="Route")
    FName RouteId;
    
    UPROPERTY(EditAnywhere, Category="Route")
    TArray<FNPCRouteWaypoint> Waypoints;
    
    UPROPERTY(EditAnywhere, Category="Route")
    bool bIsLoop = false;
    
    // Evaluate position at distance along route
    FVector EvaluateAtDistance(float Distance) const;
    
    // Get total route length
    float GetTotalLength() const;
};
```

### 1.5 Event System

```cpp
// NPCExistenceTypes.h
UENUM(BlueprintType)
enum class ENPCEventType : uint8
{
    SegmentBoundary,    // NPC reached end of current segment
    ForcedReplan,       // Quest/state change requires replan
    DistrictTransition, // NPC entering/leaving district
    Custom
};

USTRUCT()
struct NPCFRAMEWORK_API FNPCEvent
{
    GENERATED_BODY()
    
    double Time;
    FGuid NPCId;
    ENPCEventType Type;
    
    // For heap comparison
    bool operator<(const FNPCEvent& Other) const { return Time < Other.Time; }
};
```

---

## Phase 2: NPC Visuals System

### 2.1 Visual Tier Model

```cpp
// NPCVisualTypes.h
UENUM(BlueprintType)
enum class ENPCVisualTier : uint8
{
    V0_None,        // Existence only, no actor
    V1_Proxy,       // Cheap skeletal mesh, no interaction
    V2_Interactive, // Full interaction (talk/shop/quest)
    V3_HighFidelity // Cinematic quality (conversation/cutscene)
};
```

### 2.2 Visual Archetype Asset

```cpp
// UNPCVisualArchetype.h
UCLASS(BlueprintType)
class NPCFRAMEWORK_API UNPCVisualArchetype : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="Identity")
    FName ArchetypeId;
    
    // V1: Proxy tier
    UPROPERTY(EditAnywhere, Category="V1 Proxy")
    TSoftObjectPtr<USkeletalMesh> ProxyMesh;
    
    UPROPERTY(EditAnywhere, Category="V1 Proxy")
    TSubclassOf<UAnimInstance> ProxyAnimBP;
    
    UPROPERTY(EditAnywhere, Category="V1 Proxy")
    int32 ProxyForcedLOD = 2;
    
    // V2: Interactive tier
    UPROPERTY(EditAnywhere, Category="V2 Interactive")
    TSoftObjectPtr<USkeletalMesh> InteractiveMesh;
    
    UPROPERTY(EditAnywhere, Category="V2 Interactive")
    TSubclassOf<UAnimInstance> InteractiveAnimBP;
    
    UPROPERTY(EditAnywhere, Category="V2 Interactive")
    TSubclassOf<AActor> InteractiveActorClass;
    
    // V3: High-fidelity tier
    UPROPERTY(EditAnywhere, Category="V3 HighFidelity")
    TSubclassOf<AActor> HighFidelityActorClass;
    
    UPROPERTY(EditAnywhere, Category="V3 HighFidelity")
    bool bDisableGroomForV1V2 = true;
    
    // LOD settings
    UPROPERTY(EditAnywhere, Category="LOD")
    float V1PromoteDistance = 2500.0f;   // Promote to V1 at this distance
    UPROPERTY(EditAnywhere, Category="LOD")
    float V1DemoteDistance = 3000.0f;    // Demote from V1 at this distance
    UPROPERTY(EditAnywhere, Category="LOD")
    float V2PromoteDistance = 800.0f;
    UPROPERTY(EditAnywhere, Category="LOD")
    float V2DemoteDistance = 1000.0f;
};
```

### 2.3 Visual Subsystem

```cpp
// UNPCVisualSubsystem.h
UCLASS()
class NPCFRAMEWORK_API UNPCVisualSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
    
public:
    // === PUBLIC API ===
    
    // Force a specific visual tier
    UFUNCTION(BlueprintCallable, Category="NPC|Visual")
    void EnsureVisualTier(const FGuid& NPCId, ENPCVisualTier Tier);
    
    // Release visual (demote to V0)
    UFUNCTION(BlueprintCallable, Category="NPC|Visual")
    void ReleaseVisual(const FGuid& NPCId);
    
    // Get current visual actor (if any)
    UFUNCTION(BlueprintCallable, Category="NPC|Visual")
    AActor* GetVisualActor(const FGuid& NPCId) const;
    
    // Interaction entry point
    UFUNCTION(BlueprintCallable, Category="NPC|Visual")
    void OnPlayerInteract(const FGuid& NPCId);
    
    // Get current tier
    UFUNCTION(BlueprintCallable, Category="NPC|Visual")
    ENPCVisualTier GetCurrentTier(const FGuid& NPCId) const;
    
protected:
    // === INTERNAL ===
    
    // Actor pools
    TArray<TObjectPtr<AProxyNPC>> ProxyPool;
    TArray<TObjectPtr<AInteractiveNPC>> InteractivePool;
    TArray<TObjectPtr<AHighFidelityNPC>> HighFidelityPool;
    
    // Active visuals
    TMap<FGuid, TObjectPtr<AActor>> ActiveVisuals;
    TMap<FGuid, ENPCVisualTier> CurrentTiers;
    
    // Pool settings
    int32 ProxyPoolSize = 50;
    int32 InteractivePoolSize = 20;
    int32 HighFidelityPoolSize = 5;
    
    // Reference to existence subsystem
    TObjectPtr<UNPCExistenceSubsystem> ExistenceSubsystem;
    
    // Internal methods
    AActor* AcquireFromPool(ENPCVisualTier Tier);
    void ReturnToPool(AActor* Actor, ENPCVisualTier Tier);
    void PromoteNPC(const FGuid& NPCId, ENPCVisualTier FromTier, ENPCVisualTier ToTier);
    void DemoteNPC(const FGuid& NPCId, ENPCVisualTier FromTier, ENPCVisualTier ToTier);
    void UpdateTierForDistance(const FGuid& NPCId, float Distance);
    
    // Tick for tier evaluation (low frequency)
    void EvaluateAllTiers();
    FTimerHandle TierEvaluationTimer;
    
    // Subsystem lifecycle
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
};
```

### 2.4 NPC Actor Classes

```cpp
// AProxyNPC.h (V1)
UCLASS()
class NPCFRAMEWORK_API AProxyNPC : public AActor
{
    GENERATED_BODY()
public:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USkeletalMeshComponent> MeshComponent;
    
    // Pool state
    bool bInUse = false;
    FGuid AssignedNPCId;
    
    void InitializeForNPC(const FGuid& NPCId, UNPCVisualArchetype* Archetype);
    void ReturnToPool();
    void UpdateTransform(const FTransform& Transform);
};

// AInteractiveNPC.h (V2)
UCLASS()
class NPCFRAMEWORK_API AInteractiveNPC : public ACharacter, public INPCTalkable
{
    GENERATED_BODY()
public:
    // Components
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UNPCDialogueComponent> DialogueComponent;
    
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UNPCShopComponent> ShopComponent;
    
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UNPCQuestComponent> QuestComponent;
    
    // Pool state
    bool bInUse = false;
    FGuid AssignedNPCId;
    
    void InitializeForNPC(const FGuid& NPCId, UNPCDefinition* Definition, 
                          UNPCVisualArchetype* Archetype);
    void ReturnToPool();
    
    // INPCTalkable interface
    virtual bool CanTalk() const override;
    virtual void StartDialogue(APlayerController* Player) override;
    virtual void EndDialogue() override;
};

// AHighFidelityNPC.h (V3)
UCLASS()
class NPCFRAMEWORK_API AHighFidelityNPC : public AInteractiveNPC
{
    GENERATED_BODY()
public:
    // Additional high-fidelity features
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UGroomComponent> HairGroom;
    
    // Cinematic support
    void PrepareForCinematic();
    void EndCinematic();
};
```

### 2.5 Interaction Interface

```cpp
// INPCTalkable.h
UINTERFACE(MinimalAPI, Blueprintable)
class UNPCTalkable : public UInterface
{
    GENERATED_BODY()
};

class NPCFRAMEWORK_API INPCTalkable
{
    GENERATED_BODY()
public:
    virtual bool CanTalk() const = 0;
    virtual void StartDialogue(APlayerController* Player) = 0;
    virtual void EndDialogue() = 0;
    virtual FGuid GetNPCId() const = 0;
};
```

---

## Phase 3: Plugin Packaging

### 3.1 Plugin Structure

```
Plugins/
  NPCFramework/
    NPCFramework.uplugin
    Source/
      NPCFramework/                    (Runtime Module)
        NPCFramework.Build.cs
        Public/
          NPCFramework.h               (Module header)
          Time/
            INPCTimeSource.h
            GameClockSubsystem.h
            GameClockTypes.h
          Data/
            NPCDefinition.h
            NPCScheduleAsset.h
            NPCVisualArchetype.h
            NPCRouteAsset.h
          Existence/
            NPCExistenceSubsystem.h
            NPCExistenceTypes.h
            NPCAnchorActor.h
          Visuals/
            NPCVisualSubsystem.h
            NPCVisualTypes.h
            ProxyNPC.h
            InteractiveNPC.h
            HighFidelityNPC.h
          Components/
            NPCDialogueComponent.h
            NPCShopComponent.h
            NPCQuestComponent.h
          Interfaces/
            NPCTalkable.h
            NPCQuestProvider.h
            NPCDialogueProvider.h
            NPCShopProvider.h
          Settings/
            NPCFrameworkSettings.h
        Private/
          NPCFrameworkModule.cpp
          Time/
            GameClockSubsystem.cpp
          Data/
            NPCDefinition.cpp
            NPCScheduleAsset.cpp
            NPCVisualArchetype.cpp
            NPCRouteAsset.cpp
          Existence/
            NPCExistenceSubsystem.cpp
            NPCAnchorActor.cpp
          Visuals/
            NPCVisualSubsystem.cpp
            ProxyNPC.cpp
            InteractiveNPC.cpp
            HighFidelityNPC.cpp
          Components/
            NPCDialogueComponent.cpp
            NPCShopComponent.cpp
            NPCQuestComponent.cpp
      NPCFrameworkEditor/              (Editor Module)
        NPCFrameworkEditor.Build.cs
        Private/
          NPCFrameworkEditorModule.cpp
          NPCIdGenerator.cpp           (Auto-generate GUIDs)
          NPCDefinitionValidator.cpp   (Validate assets)
          NPCScheduleEditor.cpp        (Custom schedule editor)
    Content/                           (Optional sample assets)
      Examples/
```

### 3.2 Module Dependencies

```csharp
// NPCFramework.Build.cs
public class NPCFramework : ModuleRules
{
    public NPCFramework(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        
        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "GameplayTags",
            "DeveloperSettings"
        });
        
        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "Projects"
        });
        
        // NO GameplayAbilities dependency!
    }
}
```

### 3.3 Plugin Descriptor

```json
{
    "FileVersion": 3,
    "Version": 1,
    "VersionName": "0.1.0",
    "FriendlyName": "NPC Framework",
    "Description": "Event-driven NPC existence and visual tiering system for talkable NPCs",
    "Category": "Gameplay",
    "CreatedBy": "Your Studio",
    "EnabledByDefault": true,
    "CanContainContent": true,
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

### 3.4 Asset Manager Configuration

Add to `DefaultGame.ini`:

```ini
[/Script/Engine.AssetManagerSettings]
+PrimaryAssetTypesToScan=(PrimaryAssetType="NPCDefinition",AssetBaseClass=/Script/NPCFramework.NPCDefinition,bHasBlueprintClasses=false,bIsEditorOnly=false,Directories=((Path="/Game/NPC/Definitions")))
+PrimaryAssetTypesToScan=(PrimaryAssetType="NPCSchedule",AssetBaseClass=/Script/NPCFramework.NPCScheduleAsset,bHasBlueprintClasses=false,bIsEditorOnly=false,Directories=((Path="/Game/NPC/Schedules")))
+PrimaryAssetTypesToScan=(PrimaryAssetType="NPCVisualArchetype",AssetBaseClass=/Script/NPCFramework.NPCVisualArchetype,bHasBlueprintClasses=false,bIsEditorOnly=false,Directories=((Path="/Game/NPC/VisualArchetypes")))
+PrimaryAssetTypesToScan=(PrimaryAssetType="NPCRoute",AssetBaseClass=/Script/NPCFramework.NPCRouteAsset,bHasBlueprintClasses=false,bIsEditorOnly=false,Directories=((Path="/Game/NPC/Routes")))
```

---

## Integration Interfaces

### Provider Interfaces (Game Implements)

```cpp
// INPCQuestProvider.h
UINTERFACE(MinimalAPI, Blueprintable)
class UNPCQuestProvider : public UInterface { GENERATED_BODY() };

class NPCFRAMEWORK_API INPCQuestProvider
{
    GENERATED_BODY()
public:
    virtual int32 GetQuestStage(FName QuestId) const = 0;
    virtual bool IsQuestFlagSet(FName FlagName) const = 0;
    virtual TArray<FName> GetActiveQuestIds() const = 0;
};

// INPCDialogueProvider.h
UINTERFACE(MinimalAPI, Blueprintable)
class UNPCDialogueProvider : public UInterface { GENERATED_BODY() };

class NPCFRAMEWORK_API INPCDialogueProvider
{
    GENERATED_BODY()
public:
    virtual void StartDialogueForNPC(const FGuid& NPCId, APlayerController* Player) = 0;
    virtual bool HasDialogueAvailable(const FGuid& NPCId) const = 0;
};

// INPCShopProvider.h
UINTERFACE(MinimalAPI, Blueprintable)
class UNPCShopProvider : public UInterface { GENERATED_BODY() };

class NPCFRAMEWORK_API INPCShopProvider
{
    GENERATED_BODY()
public:
    virtual void OpenShopForNPC(const FGuid& NPCId, APlayerController* Player) = 0;
    virtual bool IsShopOpen(const FGuid& NPCId) const = 0;
};
```

---

## Implementation Checklist

### Phase 0: GameClock (Foundation)
- [ ] Create `INPCTimeSource` interface
- [ ] Implement `UGameClockSubsystem` with Stardew-style time
- [ ] Add time events (minute/hour/day/season changed)
- [ ] Implement pause/resume with reason tracking
- [ ] Implement time skip (sleep, fast travel)
- [ ] Add `UNPCFrameworkSettings` for configuration
- [ ] Test time injection from external source

### Phase 1: NPC Existence
- [ ] Create `UNPCDefinition` PrimaryDataAsset
- [ ] Create `UNPCScheduleAsset` with schedule entries
- [ ] Create `UNPCRouteAsset` with waypoint evaluation
- [ ] Create `ANPCAnchorActor` and anchor registry
- [ ] Implement `FNPCRecord` and `FNPCPlan` structs
- [ ] Implement `UNPCExistenceSubsystem`
  - [ ] Asset loading via Asset Manager
  - [ ] Event heap (min-heap) for schedule boundaries
  - [ ] `EvaluateTransformAtTime()` analytic evaluation
  - [ ] Spatial hash for nearby queries
  - [ ] Plan invalidation on state changes
- [ ] Implement save/load for NPC records
- [ ] Profile: verify no O(N) per-second loops

### Phase 2: NPC Visuals
- [ ] Create `UNPCVisualArchetype` mapping asset
- [ ] Create `AProxyNPC` (V1 tier)
- [ ] Create `AInteractiveNPC` (V2 tier)
- [ ] Create `AHighFidelityNPC` (V3 tier)
- [ ] Implement `UNPCVisualSubsystem`
  - [ ] Actor pools with acquire/release
  - [ ] Tier promotion/demotion with hysteresis
  - [ ] Distance-based tier evaluation
- [ ] Create interaction components
  - [ ] `UNPCDialogueComponent`
  - [ ] `UNPCShopComponent`
  - [ ] `UNPCQuestComponent`
- [ ] Implement `INPCTalkable` interface
- [ ] Profile: verify bounded active skeletal count

### Phase 3: Plugin Packaging
- [ ] Create plugin folder structure
- [ ] Create `NPCFramework.uplugin`
- [ ] Create `NPCFramework.Build.cs` (runtime)
- [ ] Create `NPCFrameworkEditor.Build.cs` (editor)
- [ ] Move all classes to plugin
- [ ] Create provider interfaces
- [ ] Add Asset Manager configuration
- [ ] Create editor utilities
  - [ ] NPC ID generator
  - [ ] Asset validator
- [ ] Test plugin enable/disable
- [ ] Test in packaged build

---

## Acceptance Criteria

1. **500-1000 NPC definitions** load with stable IDs and DataTable lookups
2. **No global tick loop** - event-driven schedule updates only
3. **Analytic transform evaluation** - compute location on-demand
4. **Visual tier system** works with pooling (bounded active count)
5. **GAS isolation** - no forced ASC, no GE application
6. **Time system** is injectable or standalone
7. **Save/load** preserves NPC state across sessions
8. **Plugin** can be enabled/disabled cleanly

---

## Next Steps

1. Review this plan and provide feedback
2. Switch to **Code mode** to begin implementation
3. Start with Phase 0 (GameClock) as foundation
4. Proceed through phases sequentially

