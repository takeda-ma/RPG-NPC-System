# NPCFramework Class Diagrams

## Overview

This document contains Mermaid diagrams illustrating the architecture and relationships between classes in the NPCFramework plugin.

---

## 1. High-Level System Architecture

```mermaid
flowchart TB
    subgraph MainProject[Main Game Project]
        QS[Quest System]
        DS[Dialogue System]
        SS[Shop System]
        GI[Game Instance]
    end
    
    subgraph NPCFramework[NPCFramework Plugin]
        subgraph TimeModule[Time Module]
            ITS[INPCTimeSource]
            GCS[UGameClockSubsystem]
        end
        
        subgraph ExistenceModule[Existence Module]
            NES[UNPCExistenceSubsystem]
            NDef[UNPCDefinition]
            NSch[UNPCScheduleAsset]
            NAA[ANPCAnchorActor]
        end
        
        subgraph VisualsModule[Visuals Module]
            NVS[UNPCVisualSubsystem]
            PNP[AProxyNPC]
            INP[AInteractiveNPC]
            HFN[AHighFidelityNPC]
        end
        
        subgraph ComponentsModule[Components Module]
            NDC[UNPCDialogueComponent]
            NSC[UNPCShopComponent]
            NQC[UNPCQuestComponent]
        end
    end
    
    GI -.->|Optional: Inject| ITS
    GCS -->|Implements| ITS
    NES -->|Uses| ITS
    NES -->|Loads| NDef
    NES -->|Loads| NSch
    NES -->|Queries| NAA
    NVS -->|Reads from| NES
    NVS -->|Spawns| PNP
    NVS -->|Spawns| INP
    NVS -->|Spawns| HFN
    INP -->|Has| NDC
    INP -->|Has| NSC
    INP -->|Has| NQC
    NDC -.->|Calls| DS
    NSC -.->|Calls| SS
    NQC -.->|Calls| QS
```

---

## 2. Time System Class Diagram

```mermaid
classDiagram
    class INPCTimeSource {
        <<interface>>
        +GetGameTimeSeconds() double
        +GetTimeOfDayNormalized() float
        +GetCurrentMinute() int32
        +GetCurrentHour() int32
        +GetCurrentDay() int32
        +GetCurrentSeason() int32
        +IsPaused() bool
        +GetTimeScale() float
        +OnMinuteChanged() FOnMinuteChanged
        +OnHourChanged() FOnHourChanged
        +OnDayChanged() FOnDayChanged
        +OnSeasonChanged() FOnSeasonChanged
    }
    
    class UGameClockSubsystem {
        +TimeScale : float
        +MinutesPerDay : int32
        +DaysPerSeason : int32
        -CurrentDay : int32
        -CurrentSeason : int32
        -CurrentMinute : int32
        -AccumulatedTime : float
        -bPaused : bool
        -PauseReasons : TArray~FName~
        +PauseTime(Reason)
        +ResumeTime(Reason)
        +AdvanceTime(Minutes)
        +SkipToTime(TargetMinute)
        +SkipToNextDay()
        #Tick(DeltaTime)
    }
    
    class UNPCFrameworkSettings {
        +CustomTimeSourceClass : TSubclassOf
        +bUseBuiltInGameClock : bool
        +DefaultTimeScale : float
        +StartingHour : int32
    }
    
    class FOnMinuteChanged {
        <<delegate>>
        +Broadcast(NewMinute)
    }
    
    class FOnHourChanged {
        <<delegate>>
        +Broadcast(NewHour)
    }
    
    class FOnDayChanged {
        <<delegate>>
        +Broadcast(NewDay, NewSeason)
    }
    
    INPCTimeSource <|.. UGameClockSubsystem : implements
    UGameClockSubsystem --> FOnMinuteChanged
    UGameClockSubsystem --> FOnHourChanged
    UGameClockSubsystem --> FOnDayChanged
    UNPCFrameworkSettings ..> UGameClockSubsystem : configures
```

---

## 3. NPC Data Model Class Diagram

```mermaid
classDiagram
    class UNPCDefinition {
        <<PrimaryDataAsset>>
        +NPCId : FGuid
        +DisplayName : FText
        +NPCTag : FName
        +DialogueHandle : FDataTableRowHandle
        +QuestHandle : FDataTableRowHandle
        +ShopAsset : TSoftObjectPtr
        +ScheduleAsset : TSoftObjectPtr
        +HomeAnchorId : FName
        +WorkAnchorId : FName
        +VisualArchetypeId : FName
        +GetPrimaryAssetId() FPrimaryAssetId
    }
    
    class UNPCScheduleAsset {
        <<DataAsset>>
        +DailySchedule : TArray~FNPCScheduleEntry~
        +GetEntryForTime(Minute, Season, Flags) FNPCScheduleEntry
    }
    
    class FNPCScheduleEntry {
        <<struct>>
        +StartMinute : int32
        +EndMinute : int32
        +ActivityType : ENPCSegmentType
        +AnchorId : FName
        +RouteId : FName
        +MovementSpeed : float
        +RequiredQuestFlags : TArray~FName~
        +ValidSeasons : TArray~int32~
    }
    
    class UNPCRouteAsset {
        <<DataAsset>>
        +RouteId : FName
        +Waypoints : TArray~FNPCRouteWaypoint~
        +bIsLoop : bool
        +EvaluateAtDistance(Distance) FVector
        +GetTotalLength() float
    }
    
    class FNPCRouteWaypoint {
        <<struct>>
        +Position : FVector
        +CumulativeDistance : float
        +WaitTime : float
    }
    
    class UNPCVisualArchetype {
        <<DataAsset>>
        +ArchetypeId : FName
        +ProxyMesh : TSoftObjectPtr
        +ProxyAnimBP : TSubclassOf
        +InteractiveMesh : TSoftObjectPtr
        +InteractiveAnimBP : TSubclassOf
        +InteractiveActorClass : TSubclassOf
        +HighFidelityActorClass : TSubclassOf
        +V1PromoteDistance : float
        +V1DemoteDistance : float
        +V2PromoteDistance : float
        +V2DemoteDistance : float
    }
    
    UNPCDefinition --> UNPCScheduleAsset : references
    UNPCDefinition --> UNPCVisualArchetype : references
    UNPCScheduleAsset --> FNPCScheduleEntry : contains
    UNPCScheduleAsset --> UNPCRouteAsset : references
    UNPCRouteAsset --> FNPCRouteWaypoint : contains
```

---

## 4. NPC Runtime State Class Diagram

```mermaid
classDiagram
    class FNPCRecord {
        <<struct, SaveGame>>
        +NPCId : FGuid
        +CurrentDistrictId : FName
        +LastCommittedTransform : FTransform
        +CurrentPlan : FNPCPlan
        +RandomSeed : uint32
        +StateFlags : TMap~FName, int32~
        +NextEventTime : double
        +ExistenceTier : ENPCExistenceTier
    }
    
    class FNPCPlan {
        <<struct>>
        +Segments : TArray~FNPCPlanSegment~
        +CurrentSegmentIndex : int32
        +SegmentStartGameTime : double
    }
    
    class FNPCPlanSegment {
        <<struct>>
        +SegmentType : ENPCSegmentType
        +AnchorId : FName
        +RouteId : FName
        +Speed : float
        +Duration : float
        +CumulativeStartTime : float
    }
    
    class FNPCEvent {
        <<struct>>
        +Time : double
        +NPCId : FGuid
        +Type : ENPCEventType
    }
    
    class ENPCSegmentType {
        <<enum>>
        IdleAtAnchor
        WalkRoute
        WorkLoop
        Custom
    }
    
    class ENPCExistenceTier {
        <<enum>>
        E0_Immediate
        E1_Near
        E2_Mid
        E3_Far
    }
    
    class ENPCEventType {
        <<enum>>
        SegmentBoundary
        ForcedReplan
        DistrictTransition
        Custom
    }
    
    FNPCRecord --> FNPCPlan : contains
    FNPCPlan --> FNPCPlanSegment : contains
    FNPCPlanSegment --> ENPCSegmentType : uses
    FNPCRecord --> ENPCExistenceTier : uses
    FNPCEvent --> ENPCEventType : uses
```

---

## 5. Existence Subsystem Class Diagram

```mermaid
classDiagram
    class UNPCExistenceSubsystem {
        <<WorldSubsystem>>
        -NPCRecords : TMap~FGuid, FNPCRecord~
        -NPCDefinitions : TMap~FGuid, UNPCDefinition~
        -AnchorRegistry : TMap~FName, FTransform~
        -EventHeap : TArray~FNPCEvent~
        -SpatialHash : TMap~FIntVector, TArray~
        -TimeSource : INPCTimeSource
        +EvaluateTransformAtTime(NPCId, GameTime) FTransform
        +GetNPCDefinition(NPCId) UNPCDefinition
        +GetNPCStateFlag(NPCId, FlagName, OutValue) bool
        +SetNPCStateFlag(NPCId, FlagName, Value)
        +GetNPCsInRadius(Location, Radius) TArray~FGuid~
        +GetNPCsInDistrict(DistrictId) TArray~FGuid~
        +InvalidatePlanForNPC(NPCId)
        +NotifyQuestStageChanged(QuestId)
        +GetAllRecordsForSave() TArray~FNPCRecord~
        +LoadRecordsFromSave(Records)
        #ProcessEventHeap()
        #AdvanceNPCToSegment(Record, Index, Time)
        #RebuildPlanForNPC(Record)
        #UpdateSpatialHash(NPCId, OldLoc, NewLoc)
        #EvaluateSegmentTransform(Segment, ElapsedTime) FTransform
    }
    
    class ANPCAnchorActor {
        <<Actor>>
        +AnchorId : FName
        +AnchorType : ENPCAnchorType
        +DistrictId : FName
        +PositionOffsets : TArray~FVector~
        #BeginPlay()
        #EndPlay(Reason)
    }
    
    class ENPCAnchorType {
        <<enum>>
        Home
        Work
        Shop
        Waypoint
        Social
        Custom
    }
    
    UNPCExistenceSubsystem --> FNPCRecord : manages
    UNPCExistenceSubsystem --> UNPCDefinition : loads
    UNPCExistenceSubsystem --> ANPCAnchorActor : queries
    UNPCExistenceSubsystem --> INPCTimeSource : uses
    ANPCAnchorActor --> ENPCAnchorType : uses
```

---

## 6. Visual Subsystem Class Diagram

```mermaid
classDiagram
    class UNPCVisualSubsystem {
        <<WorldSubsystem>>
        -ProxyPool : TArray~AProxyNPC~
        -InteractivePool : TArray~AInteractiveNPC~
        -HighFidelityPool : TArray~AHighFidelityNPC~
        -ActiveVisuals : TMap~FGuid, AActor~
        -CurrentTiers : TMap~FGuid, ENPCVisualTier~
        -ExistenceSubsystem : UNPCExistenceSubsystem
        +EnsureVisualTier(NPCId, Tier)
        +ReleaseVisual(NPCId)
        +GetVisualActor(NPCId) AActor
        +OnPlayerInteract(NPCId)
        +GetCurrentTier(NPCId) ENPCVisualTier
        #AcquireFromPool(Tier) AActor
        #ReturnToPool(Actor, Tier)
        #PromoteNPC(NPCId, FromTier, ToTier)
        #DemoteNPC(NPCId, FromTier, ToTier)
        #UpdateTierForDistance(NPCId, Distance)
        #EvaluateAllTiers()
    }
    
    class ENPCVisualTier {
        <<enum>>
        V0_None
        V1_Proxy
        V2_Interactive
        V3_HighFidelity
    }
    
    class AProxyNPC {
        <<Actor>>
        +MeshComponent : USkeletalMeshComponent
        +bInUse : bool
        +AssignedNPCId : FGuid
        +InitializeForNPC(NPCId, Archetype)
        +ReturnToPool()
        +UpdateTransform(Transform)
    }
    
    class AInteractiveNPC {
        <<Character>>
        +DialogueComponent : UNPCDialogueComponent
        +ShopComponent : UNPCShopComponent
        +QuestComponent : UNPCQuestComponent
        +bInUse : bool
        +AssignedNPCId : FGuid
        +InitializeForNPC(NPCId, Definition, Archetype)
        +ReturnToPool()
        +CanTalk() bool
        +StartDialogue(Player)
        +EndDialogue()
    }
    
    class AHighFidelityNPC {
        <<Character>>
        +HairGroom : UGroomComponent
        +PrepareForCinematic()
        +EndCinematic()
    }
    
    class INPCTalkable {
        <<interface>>
        +CanTalk() bool
        +StartDialogue(Player)
        +EndDialogue()
        +GetNPCId() FGuid
    }
    
    UNPCVisualSubsystem --> ENPCVisualTier : uses
    UNPCVisualSubsystem --> AProxyNPC : pools
    UNPCVisualSubsystem --> AInteractiveNPC : pools
    UNPCVisualSubsystem --> AHighFidelityNPC : pools
    UNPCVisualSubsystem --> UNPCExistenceSubsystem : reads from
    AInteractiveNPC --|> ACharacter
    AHighFidelityNPC --|> AInteractiveNPC
    AInteractiveNPC ..|> INPCTalkable : implements
```

---

## 7. Component Class Diagram

```mermaid
classDiagram
    class UNPCDialogueComponent {
        <<ActorComponent>>
        -OwnerNPCId : FGuid
        -DialogueProvider : INPCDialogueProvider
        +InitializeForNPC(NPCId, Definition)
        +HasDialogueAvailable() bool
        +StartDialogue(Player)
        +EndDialogue()
        +OnDialogueComplete : FOnDialogueComplete
    }
    
    class UNPCShopComponent {
        <<ActorComponent>>
        -OwnerNPCId : FGuid
        -ShopProvider : INPCShopProvider
        -ShopAsset : UDataAsset
        +InitializeForNPC(NPCId, Definition)
        +IsShopOpen() bool
        +OpenShop(Player)
        +CloseShop()
        +OnShopClosed : FOnShopClosed
    }
    
    class UNPCQuestComponent {
        <<ActorComponent>>
        -OwnerNPCId : FGuid
        -QuestProvider : INPCQuestProvider
        +InitializeForNPC(NPCId, Definition)
        +HasQuestAvailable() bool
        +GetQuestStage() int32
        +OnQuestUpdated : FOnQuestUpdated
    }
    
    class INPCDialogueProvider {
        <<interface>>
        +StartDialogueForNPC(NPCId, Player)
        +HasDialogueAvailable(NPCId) bool
    }
    
    class INPCShopProvider {
        <<interface>>
        +OpenShopForNPC(NPCId, Player)
        +IsShopOpen(NPCId) bool
    }
    
    class INPCQuestProvider {
        <<interface>>
        +GetQuestStage(QuestId) int32
        +IsQuestFlagSet(FlagName) bool
        +GetActiveQuestIds() TArray~FName~
    }
    
    UNPCDialogueComponent --> INPCDialogueProvider : uses
    UNPCShopComponent --> INPCShopProvider : uses
    UNPCQuestComponent --> INPCQuestProvider : uses
```

---

## 8. Event Flow Sequence Diagram

```mermaid
sequenceDiagram
    participant GC as GameClockSubsystem
    participant ES as ExistenceSubsystem
    participant VS as VisualSubsystem
    participant Pool as Actor Pool
    participant NPC as Interactive NPC
    participant Player
    
    Note over GC: Time advances
    GC->>GC: Tick accumulates time
    GC->>ES: OnMinuteChanged broadcast
    
    ES->>ES: ProcessEventHeap
    ES->>ES: Pop events where Time <= Now
    ES->>ES: AdvanceNPCToSegment
    ES->>ES: Push next boundary event
    
    Note over VS: Periodic tier evaluation
    VS->>ES: GetNPCsInRadius for player
    ES-->>VS: Return nearby NPC IDs
    
    loop For each nearby NPC
        VS->>ES: EvaluateTransformAtTime
        ES-->>VS: Return FTransform
        VS->>VS: UpdateTierForDistance
        
        alt Distance < V2 threshold
            VS->>Pool: AcquireFromPool V2
            Pool-->>VS: Return AInteractiveNPC
            VS->>NPC: InitializeForNPC
            VS->>NPC: SetActorTransform
        end
    end
    
    Note over Player: Player approaches NPC
    Player->>NPC: Interact input
    NPC->>VS: OnPlayerInteract
    VS->>VS: EnsureVisualTier V3
    VS->>NPC: PrepareForCinematic
    NPC->>NPC: StartDialogue
```

---

## 9. Save/Load Flow

```mermaid
sequenceDiagram
    participant Game as Game Save System
    participant ES as ExistenceSubsystem
    participant VS as VisualSubsystem
    
    Note over Game: Save Game
    Game->>ES: GetAllRecordsForSave
    ES-->>Game: TArray of FNPCRecord
    Game->>Game: Serialize to save file
    
    Note over Game: Load Game
    Game->>Game: Deserialize from save file
    Game->>VS: Release all visuals
    VS->>VS: Return all actors to pools
    Game->>ES: LoadRecordsFromSave
    ES->>ES: Clear existing records
    ES->>ES: Populate from save data
    ES->>ES: Rebuild event heap
    ES->>ES: Rebuild spatial hash
```

---

## 10. Plugin Module Dependencies

```mermaid
flowchart LR
    subgraph UE[Unreal Engine Modules]
        Core
        CoreUObject
        Engine
        GameplayTags
        DeveloperSettings
    end
    
    subgraph Plugin[NPCFramework Plugin]
        subgraph Runtime[NPCFramework Runtime]
            Time[Time Module]
            Data[Data Module]
            Existence[Existence Module]
            Visuals[Visuals Module]
            Components[Components Module]
            Interfaces[Interfaces Module]
        end
        
        subgraph Editor[NPCFramework Editor]
            EditorUtils[Editor Utilities]
            Validators[Asset Validators]
        end
    end
    
    subgraph GameProject[Main Game Project]
        GameModule[Game Module]
        GameContent[Game Content]
    end
    
    Runtime --> Core
    Runtime --> CoreUObject
    Runtime --> Engine
    Runtime --> GameplayTags
    Runtime --> DeveloperSettings
    
    Editor --> Runtime
    Editor --> UnrealEd
    
    GameModule --> Runtime
    GameContent --> Runtime
    
    Existence --> Time
    Existence --> Data
    Visuals --> Existence
    Visuals --> Data
    Components --> Interfaces
```

---

## 11. Tier Promotion State Machine

```mermaid
stateDiagram-v2
    [*] --> V0_None: NPC Created
    
    V0_None --> V1_Proxy: Distance < 25m
    V1_Proxy --> V0_None: Distance > 30m
    
    V1_Proxy --> V2_Interactive: Distance < 8m
    V2_Interactive --> V1_Proxy: Distance > 10m
    
    V2_Interactive --> V3_HighFidelity: Player Interacts
    V3_HighFidelity --> V2_Interactive: Dialogue Ends
    
    note right of V0_None
        Existence only
        No actor spawned
        Transform computed on demand
    end note
    
    note right of V1_Proxy
        Cheap skeletal mesh
        No interaction
        Pool managed
    end note
    
    note right of V2_Interactive
        Full character
        Talk/Shop/Quest enabled
        Components active
    end note
    
    note right of V3_HighFidelity
        Cinematic quality
        Groom enabled
        During conversation only
    end note
```

---

## 12. Schedule Evaluation Flow

```mermaid
flowchart TD
    Start[EvaluateTransformAtTime Called] --> GetRecord[Get FNPCRecord]
    GetRecord --> GetSchedule[Load UNPCScheduleAsset]
    GetSchedule --> FindEntry[Find Schedule Entry for Current Time]
    
    FindEntry --> CheckConditions{Check Conditions}
    CheckConditions -->|Quest flags match| UseEntry[Use This Entry]
    CheckConditions -->|Season valid| UseEntry
    CheckConditions -->|Conditions fail| NextEntry[Try Next Entry]
    NextEntry --> CheckConditions
    
    UseEntry --> GetSegmentType{Segment Type?}
    
    GetSegmentType -->|IdleAtAnchor| GetAnchor[Get Anchor Transform]
    GetAnchor --> ApplyOffset[Apply Deterministic Offset]
    ApplyOffset --> ReturnTransform[Return FTransform]
    
    GetSegmentType -->|WalkRoute| LoadRoute[Load UNPCRouteAsset]
    LoadRoute --> CalcDistance[Distance = Speed * ElapsedTime]
    CalcDistance --> EvalRoute[EvaluateAtDistance]
    EvalRoute --> ReturnTransform
    
    GetSegmentType -->|WorkLoop| GetWorkAnchor[Get Work Anchor]
    GetWorkAnchor --> ApplyMicroWander[Apply Micro-Wander if E1]
    ApplyMicroWander --> ReturnTransform
```

