# NPC Framework - Phase 3: NPC Visuals Implementation Plan

## Overview

Phase 3 implements the visual spawning system that bridges the existence layer (Phase 2) with actual rendered NPC actors in the world. The key insight is that **existence is authoritative** - visuals are just a representation that gets spawned/despawned based on player proximity.

### Your Existing Assets

You have existing NPC Blueprints:
- `BP_Lykan_The_Blacksmith` - with custom Animation Blueprint
- `BP_Lyra_The_Dancer` - with custom Animation Blueprint

These are **full character Blueprints**, not just skeletal meshes. This changes our approach - we'll use a **direct Blueprint spawning** model rather than generic skeletal mesh pooling.

---

## Architecture Decision: Direct BP Spawning vs Generic Pooling

### Option A: Generic Skeletal Mesh Pooling (Original Plan)
```
Pool of generic skeletal actors
  → Apply mesh/anim at runtime
  → More memory efficient for 100s of similar NPCs
  → Loses Blueprint-specific logic
```

### Option B: Direct Blueprint Spawning (Recommended for Your Case)
```
Spawn actual BP_Lykan_The_Blacksmith when needed
  → Keeps all Blueprint logic, components, animations
  → Each NPC type has its own pool
  → Better for unique, hand-crafted NPCs
```

**Recommendation**: Use **Option B** since your NPCs are unique characters with custom Blueprints and animations. This preserves all your existing work.

---

## System Architecture

```
┌─────────────────────────────────────────────────────────────────┐
│                    UNPCVisualSubsystem                          │
│                    (UWorldSubsystem)                            │
├─────────────────────────────────────────────────────────────────┤
│  Responsibilities:                                              │
│  - Evaluate which NPCs need visuals (distance-based)            │
│  - Spawn/despawn NPC actors                                     │
│  - Manage per-archetype pools                                   │
│  - Sync actor positions with existence transforms               │
│  - Handle tier promotion/demotion                               │
└─────────────────────────────────────────────────────────────────┘
         │                    │                    │
         ▼                    ▼                    ▼
┌─────────────────┐  ┌─────────────────┐  ┌─────────────────┐
│ Pool: Blacksmith│  │ Pool: Dancer    │  │ Pool: Generic   │
│ BP_Lykan_...    │  │ BP_Lyra_...     │  │ (future NPCs)   │
└─────────────────┘  └─────────────────┘  └─────────────────┘
```

---

## Visual Tier Model (Simplified for Your Use Case)

Since you're using full Blueprint actors, we simplify to 2 tiers:

| Tier | Name | Description | Actor State |
|------|------|-------------|-------------|
| V0 | None | Existence only, no visual | No actor spawned |
| V2 | Interactive | Full Blueprint NPC | Actor spawned and active |

> **Note**: V1 (Proxy) and V3 (MetaHuman) tiers can be added later if needed.

### Distance Thresholds

```
Player ──────────────────────────────────────────────────► Distance
        │                    │
        │    V2 Zone         │         V0 Zone
        │  (Actor Spawned)   │      (No Actor)
        │                    │
        0m              SpawnDistance            ∞
                        (e.g., 50m)
```

With hysteresis to prevent thrashing:
- **Spawn at**: 50m (5000 cm)
- **Despawn at**: 60m (6000 cm)

---

## Data Model Updates

### Updated UNPCVisualArchetype

```cpp
UCLASS(BlueprintType)
class NPCFRAMEWORK_API UNPCVisualArchetype : public UDataAsset
{
    GENERATED_BODY()

public:
    // ==================== Identity ====================
    
    /** Unique identifier for this archetype */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
    FName ArchetypeId;

    /** Display name */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
    FText DisplayName;

    // ==================== Actor Class ====================
    
    /** 
     * The Blueprint class to spawn for this NPC.
     * Example: BP_Lykan_The_Blacksmith
     */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Actor")
    TSoftClassPtr<AActor> NPCActorClass;

    // ==================== Distance Settings ====================
    
    /** Distance at which to spawn the visual (cm) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Distance")
    float SpawnDistance = 5000.0f;

    /** Distance at which to despawn the visual (cm) - should be > SpawnDistance */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Distance")
    float DespawnDistance = 6000.0f;

    // ==================== Pooling ====================
    
    /** Number of actors to pre-spawn in pool (0 = no pooling, spawn on demand) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Pooling")
    int32 PoolSize = 0;

    /** Whether to use pooling for this archetype */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Pooling")
    bool bUsePooling = false;

    // ==================== Animation ====================
    
    /** Default animation to play when idle */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Animation")
    TSoftObjectPtr<UAnimSequence> IdleAnimation;

    /** Animation Blueprint class (if not set in the actor) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Animation")
    TSoftClassPtr<UAnimInstance> AnimBlueprintClass;
};
```

### Updated UNPCDefinition (Add Visual Reference)

The existing `UNPCDefinition` already has:
```cpp
/** Visual archetype ID for spawning the correct visual representation */
UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Visuals")
FName VisualArchetypeId;

/** Direct reference to visual archetype asset */
UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Visuals")
TSoftObjectPtr<UNPCVisualArchetype> VisualArchetype;
```

---

## UNPCVisualSubsystem Design

### Header Structure

```cpp
UCLASS()
class NPCFRAMEWORK_API UNPCVisualSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    // ==================== Lifecycle ====================
    
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual bool IsTickable() const override { return true; }
    virtual TStatId GetStatId() const override;

    // ==================== Visual Management ====================
    
    /** Force spawn a visual for an NPC (ignores distance) */
    UFUNCTION(BlueprintCallable, Category = "NPC|Visual")
    AActor* SpawnVisualForNPC(const FGuid& NPCId);

    /** Force despawn a visual for an NPC */
    UFUNCTION(BlueprintCallable, Category = "NPC|Visual")
    void DespawnVisualForNPC(const FGuid& NPCId);

    /** Get the spawned actor for an NPC (nullptr if not spawned) */
    UFUNCTION(BlueprintCallable, Category = "NPC|Visual")
    AActor* GetVisualActorForNPC(const FGuid& NPCId) const;

    /** Check if an NPC has a spawned visual */
    UFUNCTION(BlueprintCallable, Category = "NPC|Visual")
    bool HasVisualForNPC(const FGuid& NPCId) const;

    // ==================== Configuration ====================
    
    /** Set the reference point for distance calculations (usually player) */
    UFUNCTION(BlueprintCallable, Category = "NPC|Visual")
    void SetReferenceLocation(const FVector& Location);

    /** Set reference to follow an actor (usually player pawn) */
    UFUNCTION(BlueprintCallable, Category = "NPC|Visual")
    void SetReferenceActor(AActor* Actor);

    // ==================== Events ====================
    
    UPROPERTY(BlueprintAssignable, Category = "NPC|Visual|Events")
    FOnNPCVisualSpawned OnNPCVisualSpawned;

    UPROPERTY(BlueprintAssignable, Category = "NPC|Visual|Events")
    FOnNPCVisualDespawned OnNPCVisualDespawned;

protected:
    /** Map of NPC ID to spawned actor */
    UPROPERTY()
    TMap<FGuid, TObjectPtr<AActor>> ActiveVisuals;

    /** Reference to existence subsystem */
    UPROPERTY()
    TObjectPtr<UNPCExistenceSubsystem> ExistenceSubsystem;

    /** Actor to follow for distance calculations */
    UPROPERTY()
    TWeakObjectPtr<AActor> ReferenceActor;

    /** Manual reference location (used if ReferenceActor is null) */
    FVector ReferenceLocation;

    /** Timer for evaluation interval */
    float EvaluationTimer = 0.0f;

    /** Cached archetype map */
    TMap<FName, TObjectPtr<UNPCVisualArchetype>> ArchetypeCache;

    // ==================== Internal Methods ====================
    
    void EvaluateVisualTiers();
    void SpawnVisualInternal(const FGuid& NPCId, UNPCVisualArchetype* Archetype);
    void DespawnVisualInternal(const FGuid& NPCId);
    void SyncVisualTransform(const FGuid& NPCId, AActor* Actor);
    UNPCVisualArchetype* GetArchetypeForNPC(const FGuid& NPCId);
    FVector GetReferenceLocation() const;
};
```

### Key Implementation Details

#### Tick Logic (Evaluation)

```cpp
void UNPCVisualSubsystem::Tick(float DeltaTime)
{
    EvaluationTimer += DeltaTime;
    
    // Only evaluate every N seconds (configurable)
    if (EvaluationTimer < EvaluationInterval)
    {
        return;
    }
    EvaluationTimer = 0.0f;

    EvaluateVisualTiers();
    
    // Sync transforms for active visuals
    for (auto& Pair : ActiveVisuals)
    {
        if (Pair.Value)
        {
            SyncVisualTransform(Pair.Key, Pair.Value);
        }
    }
}

void UNPCVisualSubsystem::EvaluateVisualTiers()
{
    const FVector RefLocation = GetReferenceLocation();
    const double CurrentTime = ExistenceSubsystem->GetCurrentGameTime();
    
    // Get all NPC IDs
    TArray<FGuid> AllNPCs = ExistenceSubsystem->GetAllNPCIds();
    
    for (const FGuid& NPCId : AllNPCs)
    {
        // Skip inactive NPCs
        if (!ExistenceSubsystem->IsNPCActive(NPCId))
        {
            if (HasVisualForNPC(NPCId))
            {
                DespawnVisualInternal(NPCId);
            }
            continue;
        }

        // Get NPC position from existence
        FTransform NPCTransform = ExistenceSubsystem->EvaluateCurrentTransform(NPCId);
        float Distance = FVector::Dist(RefLocation, NPCTransform.GetLocation());

        // Get archetype for distance thresholds
        UNPCVisualArchetype* Archetype = GetArchetypeForNPC(NPCId);
        if (!Archetype)
        {
            continue;
        }

        bool bHasVisual = HasVisualForNPC(NPCId);

        // Spawn if close enough and not spawned
        if (!bHasVisual && Distance <= Archetype->SpawnDistance)
        {
            SpawnVisualInternal(NPCId, Archetype);
        }
        // Despawn if too far and spawned
        else if (bHasVisual && Distance > Archetype->DespawnDistance)
        {
            DespawnVisualInternal(NPCId);
        }
    }
}
```

#### Spawning Logic

```cpp
void UNPCVisualSubsystem::SpawnVisualInternal(const FGuid& NPCId, UNPCVisualArchetype* Archetype)
{
    if (!Archetype || Archetype->NPCActorClass.IsNull())
    {
        return;
    }

    // Load the actor class
    UClass* ActorClass = Archetype->NPCActorClass.LoadSynchronous();
    if (!ActorClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("Failed to load actor class for NPC %s"), *NPCId.ToString());
        return;
    }

    // Get spawn transform from existence
    FTransform SpawnTransform = ExistenceSubsystem->EvaluateCurrentTransform(NPCId);

    // Spawn the actor
    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    
    AActor* SpawnedActor = GetWorld()->SpawnActor<AActor>(ActorClass, SpawnTransform, SpawnParams);
    
    if (SpawnedActor)
    {
        ActiveVisuals.Add(NPCId, SpawnedActor);
        
        // Initialize the NPC actor with its definition
        if (INPCVisualInterface* NPCInterface = Cast<INPCVisualInterface>(SpawnedActor))
        {
            NPCInterface->InitializeFromDefinition(ExistenceSubsystem->GetNPCDefinition(NPCId));
        }
        
        OnNPCVisualSpawned.Broadcast(NPCId, SpawnedActor);
        
        UE_LOG(LogTemp, Verbose, TEXT("Spawned visual for NPC %s"), *NPCId.ToString());
    }
}
```

---

## Interface for NPC Actors

Create an interface that your BP actors can implement:

```cpp
UINTERFACE(MinimalAPI, Blueprintable)
class UNPCVisualInterface : public UInterface
{
    GENERATED_BODY()
};

class NPCFRAMEWORK_API INPCVisualInterface
{
    GENERATED_BODY()

public:
    /** Called when the visual is spawned and linked to an NPC definition */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
    void InitializeFromDefinition(UNPCDefinition* Definition);

    /** Called when the visual's transform should be updated */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
    void UpdateTransform(const FTransform& NewTransform);

    /** Called when the NPC's schedule segment changes */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
    void OnSegmentChanged(ENPCSegmentType NewSegmentType);

    /** Called before the visual is despawned */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
    void OnDespawning();

    /** Get the NPC ID this visual represents */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Visual")
    FGuid GetNPCId() const;
};
```

---

## Integration with Your Existing Blueprints

### Step 1: Create Visual Archetype for Each NPC

Create `DA_Visual_Blacksmith`:
```
Archetype Id: Blacksmith
Display Name: "Blacksmith Visual"
NPC Actor Class: BP_Lykan_The_Blacksmith
Spawn Distance: 5000 (50m)
Despawn Distance: 6000 (60m)
Pool Size: 0 (no pooling for unique NPCs)
```

Create `DA_Visual_Dancer`:
```
Archetype Id: Dancer
Display Name: "Dancer Visual"
NPC Actor Class: BP_Lyra_The_Dancer
Spawn Distance: 5000
Despawn Distance: 6000
```

### Step 2: Link Archetype to NPC Definition

In `DA_NPC_Blacksmith`:
```
Visual Archetype Id: Blacksmith
Visual Archetype: DA_Visual_Blacksmith
```

### Step 3: Implement Interface in Your Blueprints (Optional)

In `BP_Lykan_The_Blacksmith`:
1. Add `NPCVisualInterface` to Class Settings → Interfaces
2. Implement `InitializeFromDefinition`:
   - Store the NPC Definition reference
   - Set up any initial state
3. Implement `UpdateTransform`:
   - Smoothly move to new position (or teleport if far)
4. Implement `OnSegmentChanged`:
   - Trigger appropriate animations (working, idle, walking)

---

## Implementation Checklist

### Phase 3.1: Core Visual Subsystem
- [ ] Expand `UNPCVisualArchetype` with full properties
- [ ] Create `INPCVisualInterface`
- [ ] Create `UNPCVisualSubsystem` header
- [ ] Implement `UNPCVisualSubsystem::Initialize/Deinitialize`
- [ ] Implement `UNPCVisualSubsystem::Tick`
- [ ] Implement `EvaluateVisualTiers()`
- [ ] Implement `SpawnVisualInternal()`
- [ ] Implement `DespawnVisualInternal()`
- [ ] Implement `SyncVisualTransform()`

### Phase 3.2: Integration
- [ ] Create Visual Archetype assets for your NPCs
- [ ] Link archetypes to NPC Definitions
- [ ] Test spawning/despawning based on distance
- [ ] Verify transform sync works

### Phase 3.3: Blueprint Integration (Optional)
- [ ] Implement `INPCVisualInterface` in your BP actors
- [ ] Add animation triggers based on segment type
- [ ] Test full integration

### Phase 3.4: Optimization (Future)
- [ ] Add pooling support for generic NPCs
- [ ] Add LOD support (V1 proxy tier)
- [ ] Add async loading for actor classes

---

## File Structure

```
Plugins/NPCFramework/Source/NPCFramework/
  Public/
    Visuals/
      NPCVisualArchetype.h      (expand existing)
      NPCVisualSubsystem.h      (new)
      NPCVisualInterface.h      (new)
      NPCVisualTypes.h          (new - enums, structs)
  Private/
    Visuals/
      NPCVisualArchetype.cpp    (expand existing)
      NPCVisualSubsystem.cpp    (new)
```

---

## Testing Plan

### Test 1: Basic Spawn/Despawn
1. Place player at origin
2. Create NPC with home anchor at (0, 5000, 0) - exactly at spawn distance
3. Verify NPC spawns
4. Move player away to (0, -2000, 0)
5. Verify NPC despawns when distance > 6000

### Test 2: Transform Sync
1. Spawn NPC visual
2. Advance game time to change schedule segment
3. Verify visual moves to new anchor location

### Test 3: Multiple NPCs
1. Create 10 NPCs at various distances
2. Walk toward them
3. Verify they spawn/despawn correctly as you approach/leave

### Test 4: Performance
1. Create 100 NPC definitions
2. Walk through area
3. Verify frame rate stays stable
4. Check that only nearby NPCs have spawned actors

---

## Questions to Clarify

Before implementation, please confirm:

1. **Animation Control**: Should the visual subsystem tell your BP actors what animation to play based on segment type, or do your BPs handle that internally?

2. **Movement**: When an NPC's position changes (e.g., walking route), should the visual:
   - Teleport to new position?
   - Smoothly interpolate?
   - Use navmesh movement?

3. **Interaction**: When player interacts with an NPC, should the visual subsystem be notified? (For potential tier promotion to V3)

4. **Pooling**: For your unique NPCs (Blacksmith, Dancer), pooling doesn't make sense. But do you plan to have generic NPCs (townspeople, guards) that could benefit from pooling?
