# NPC Framework - Phase 3: Refined Architecture (SRP Design)

## Design Principles Applied

Based on your requirements:
1. **NavMesh AI** for NPC movement
2. **SRP (Single Responsibility Principle)** - each component does one thing well
3. **Loose coupling** - components communicate via interfaces/events
4. **10-100 NPCs visible** at once (not 500-1000)
5. **Unique NPCs** with individual skeletal meshes
6. **Interaction tier promotion** for close-up/high detail

---

## Architecture Overview

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                           EXISTENCE LAYER (Phase 2)                         │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                    UNPCExistenceSubsystem                            │   │
│  │  - Authoritative NPC data (position, schedule, state)               │   │
│  │  - Event-driven schedule transitions                                 │   │
│  │  - Analytic transform evaluation                                     │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────────────────┘
                                    │
                                    │ Provides: Transform, SegmentType, NPCId
                                    ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                           VISUAL LAYER (Phase 3)                            │
│                                                                             │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                    UNPCVisualSubsystem                               │   │
│  │  RESPONSIBILITY: Spawn/Despawn decisions only                       │   │
│  │  - Evaluate distance to player                                       │   │
│  │  - Decide when to spawn/despawn actors                              │   │
│  │  - Manage active visual map (NPCId → Actor)                         │   │
│  │  - Handle interaction tier promotion                                 │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                    │                                        │
│                                    │ Spawns/Manages                         │
│                                    ▼                                        │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                    NPC Actor (Your BP)                               │   │
│  │  BP_Lykan_The_Blacksmith, BP_Lyra_The_Dancer, etc.                  │   │
│  │                                                                      │   │
│  │  Components (SRP):                                                   │   │
│  │  ┌─────────────────┐ ┌─────────────────┐ ┌─────────────────┐        │   │
│  │  │ UNPCIdentity    │ │ UNPCMovement    │ │ UNPCAnimation   │        │   │
│  │  │ Component       │ │ Component       │ │ State Component │        │   │
│  │  │                 │ │                 │ │                 │        │   │
│  │  │ - NPCId         │ │ - NavMesh AI    │ │ - Current State │        │   │
│  │  │ - Definition    │ │ - Move to loc   │ │ - State machine │        │   │
│  │  │ - State flags   │ │ - Path follow   │ │ - Anim notify   │        │   │
│  │  └─────────────────┘ └─────────────────┘ └─────────────────┘        │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## Component Responsibilities (SRP)

### 1. UNPCVisualSubsystem
**Single Responsibility**: Manage visual actor lifecycle

```
DOES:
✓ Evaluate which NPCs need visuals (distance check)
✓ Spawn actors when NPCs enter visual range
✓ Despawn actors when NPCs leave visual range
✓ Track active visuals (NPCId → Actor mapping)
✓ Handle interaction-triggered tier changes
✓ Broadcast spawn/despawn events

DOES NOT:
✗ Control NPC movement (that's the actor's job)
✗ Control animations (that's the actor's job)
✗ Know about NPC schedules (existence subsystem's job)
✗ Handle NPC AI behavior (actor's job)
```

### 2. UNPCIdentityComponent (New)
**Single Responsibility**: Link actor to NPC data

```
DOES:
✓ Store NPCId reference
✓ Cache NPC Definition
✓ Provide access to NPC state flags
✓ Notify when NPC data changes

DOES NOT:
✗ Move the actor
✗ Play animations
✗ Make spawn/despawn decisions
```

### 3. UNPCMovementComponent (New)
**Single Responsibility**: Handle NPC movement via NavMesh

```
DOES:
✓ Move actor to target location using NavMesh
✓ Handle path following
✓ Notify when movement starts/stops
✓ Handle movement speed

DOES NOT:
✗ Decide where to move (receives target from existence)
✗ Play animations (notifies animation component)
✗ Know about schedules
```

### 4. UNPCAnimationStateComponent (New)
**Single Responsibility**: Manage animation state machine

```
DOES:
✓ Track current animation state (Idle, Walking, Working, Sleeping, etc.)
✓ Transition between states
✓ Notify Animation Blueprint of state changes
✓ Handle state-specific logic

DOES NOT:
✗ Play animations directly (AnimBP does that)
✗ Move the actor
✗ Know about schedules
```

---

## Data Flow

```
┌──────────────────┐
│ Game Clock Tick  │
└────────┬─────────┘
         │
         ▼
┌──────────────────────────────────────────────────────────────┐
│ UNPCExistenceSubsystem                                       │
│ - Process schedule events                                    │
│ - Update NPC segment types                                   │
│ - Broadcast OnNPCSegmentChanged(NPCId, NewSegment)          │
└────────┬─────────────────────────────────────────────────────┘
         │
         │ Event: OnNPCSegmentChanged
         ▼
┌──────────────────────────────────────────────────────────────┐
│ UNPCVisualSubsystem                                          │
│ - Check if NPC has active visual                             │
│ - If yes, forward segment change to actor                    │
└────────┬─────────────────────────────────────────────────────┘
         │
         │ Call: Actor->OnScheduleSegmentChanged(NewSegment)
         ▼
┌──────────────────────────────────────────────────────────────┐
│ NPC Actor (BP_Lykan_The_Blacksmith)                          │
│                                                              │
│ UNPCIdentityComponent                                        │
│   └─► Receives segment change                                │
│                                                              │
│ UNPCMovementComponent                                        │
│   └─► If WalkRoute: Start moving to target anchor            │
│   └─► If Idle/Work: Stop at current location                 │
│                                                              │
│ UNPCAnimationStateComponent                                  │
│   └─► Transition to appropriate state                        │
│   └─► Notify AnimBP via interface                            │
└──────────────────────────────────────────────────────────────┘
```

---

## Animation State Machine

For scalability and loose coupling, use a state-based approach:

### ENPCAnimationState Enum

```cpp
UENUM(BlueprintType)
enum class ENPCAnimationState : uint8
{
    Idle,           // Standing still, looking around
    Walking,        // Moving to destination
    Running,        // Fast movement
    Working,        // Performing work animation
    Sleeping,       // Sleep animation
    Sitting,        // Seated
    Talking,        // In conversation
    Shopping,       // At shop counter
    Custom          // Game-specific states
};
```

### State Mapping from Schedule Segments

```cpp
ENPCAnimationState MapSegmentToAnimState(ENPCSegmentType Segment)
{
    switch (Segment)
    {
        case ENPCSegmentType::IdleAtAnchor:  return ENPCAnimationState::Idle;
        case ENPCSegmentType::WalkRoute:     return ENPCAnimationState::Walking;
        case ENPCSegmentType::WorkLoop:      return ENPCAnimationState::Working;
        case ENPCSegmentType::Sleep:         return ENPCAnimationState::Sleeping;
        case ENPCSegmentType::ShopKeeping:   return ENPCAnimationState::Shopping;
        default:                             return ENPCAnimationState::Idle;
    }
}
```

### Animation Blueprint Interface

Your AnimBP implements this interface to receive state changes:

```cpp
UINTERFACE(MinimalAPI, Blueprintable)
class UNPCAnimationInterface : public UInterface
{
    GENERATED_BODY()
};

class INPCAnimationInterface
{
    GENERATED_BODY()

public:
    /** Called when animation state should change */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Animation")
    void SetAnimationState(ENPCAnimationState NewState);

    /** Get current animation state */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Animation")
    ENPCAnimationState GetAnimationState() const;
};
```

---

## Visual Tier System

### Tiers

| Tier | Name | When | Actor State |
|------|------|------|-------------|
| V0 | None | Distance > DespawnDistance | No actor |
| V1 | Standard | SpawnDistance < Distance < DespawnDistance | Full actor, normal LOD |
| V2 | Interactive | Player interacting OR very close | Full actor, high detail |

### Tier Transitions

```
V0 (None) ──────────────────────────────────────────► V1 (Standard)
           Player enters SpawnDistance (e.g., 50m)

V1 (Standard) ──────────────────────────────────────► V0 (None)
              Player exits DespawnDistance (e.g., 60m)

V1 (Standard) ──────────────────────────────────────► V2 (Interactive)
              Player starts interaction OR enters InteractDistance

V2 (Interactive) ───────────────────────────────────► V1 (Standard)
                 Interaction ends AND outside InteractDistance
```

---

## Implementation Files

### New Files to Create

```
Plugins/NPCFramework/Source/NPCFramework/
  Public/
    Visuals/
      NPCVisualSubsystem.h          (spawn/despawn management)
      NPCVisualTypes.h              (enums, structs for visuals)
      NPCVisualInterface.h          (interface for NPC actors)
      NPCAnimationInterface.h       (interface for AnimBPs)
    Components/
      NPCIdentityComponent.h        (links actor to NPC data)
      NPCMovementComponent.h        (NavMesh movement)
      NPCAnimationStateComponent.h  (animation state machine)
  Private/
    Visuals/
      NPCVisualSubsystem.cpp
    Components/
      NPCIdentityComponent.cpp
      NPCMovementComponent.cpp
      NPCAnimationStateComponent.cpp
```

### Updated Files

```
  Public/
    Visuals/
      NPCVisualArchetype.h          (expand with full properties)
  Private/
    Visuals/
      NPCVisualArchetype.cpp        (expand implementation)
```

---

## Class Diagram

```mermaid
classDiagram
    class UNPCVisualSubsystem {
        -TMap~FGuid, AActor*~ ActiveVisuals
        -UNPCExistenceSubsystem* ExistenceSubsystem
        -AActor* ReferenceActor
        +SpawnVisualForNPC(NPCId) AActor*
        +DespawnVisualForNPC(NPCId)
        +GetVisualActorForNPC(NPCId) AActor*
        +SetInteractionTier(NPCId, Tier)
        +OnNPCVisualSpawned
        +OnNPCVisualDespawned
        -EvaluateVisualTiers()
    }

    class UNPCIdentityComponent {
        -FGuid NPCId
        -UNPCDefinition* Definition
        +Initialize(NPCId, Definition)
        +GetNPCId() FGuid
        +GetDefinition() UNPCDefinition*
        +OnScheduleSegmentChanged(Segment)
    }

    class UNPCMovementComponent {
        -UNavigationSystemV1* NavSystem
        -FVector TargetLocation
        -bool bIsMoving
        +MoveToLocation(Location)
        +StopMovement()
        +OnMovementStarted
        +OnMovementFinished
    }

    class UNPCAnimationStateComponent {
        -ENPCAnimationState CurrentState
        +SetState(NewState)
        +GetState() ENPCAnimationState
        +OnStateChanged
    }

    class INPCVisualInterface {
        <<interface>>
        +InitializeFromDefinition(Definition)
        +OnScheduleSegmentChanged(Segment)
        +OnInteractionStarted()
        +OnInteractionEnded()
        +GetNPCId() FGuid
    }

    class INPCAnimationInterface {
        <<interface>>
        +SetAnimationState(State)
        +GetAnimationState() ENPCAnimationState
    }

    UNPCVisualSubsystem --> UNPCExistenceSubsystem : reads from
    UNPCVisualSubsystem --> INPCVisualInterface : spawns actors implementing
    UNPCIdentityComponent ..|> INPCVisualInterface : implements
    UNPCAnimationStateComponent --> INPCAnimationInterface : notifies
```

---

## Implementation Order

### Phase 3.1: Core Infrastructure
1. Create `NPCVisualTypes.h` (enums, structs)
2. Create `INPCVisualInterface`
3. Create `INPCAnimationInterface`
4. Expand `UNPCVisualArchetype`

### Phase 3.2: Visual Subsystem
5. Create `UNPCVisualSubsystem` header
6. Implement spawn/despawn logic
7. Implement distance evaluation
8. Implement tier management

### Phase 3.3: Actor Components
9. Create `UNPCIdentityComponent`
10. Create `UNPCMovementComponent` (NavMesh integration)
11. Create `UNPCAnimationStateComponent`

### Phase 3.4: Integration
12. Create test NPC actor with components
13. Test spawn/despawn
14. Test movement
15. Test animation state transitions

---

## Usage Example

### Setting Up an NPC Blueprint

1. **Create Blueprint** from your existing `BP_Lykan_The_Blacksmith`

2. **Add Components**:
   - `UNPCIdentityComponent`
   - `UNPCMovementComponent`
   - `UNPCAnimationStateComponent`

3. **Implement Interface** `INPCVisualInterface`:

```
Event: InitializeFromDefinition(Definition)
  │
  ├─► NPCIdentityComponent.Initialize(Definition.NPCId, Definition)
  │
  └─► NPCAnimationStateComponent.SetState(Idle)
```

```
Event: OnScheduleSegmentChanged(NewSegment)
  │
  ├─► Get target anchor from Existence Subsystem
  │
  ├─► If WalkRoute:
  │     └─► NPCMovementComponent.MoveToLocation(AnchorLocation)
  │
  └─► NPCAnimationStateComponent.SetState(MapSegmentToAnimState(NewSegment))
```

4. **Animation Blueprint**:
   - Implement `INPCAnimationInterface`
   - Use state machine driven by `GetAnimationState()`

---

## Questions Resolved

| Question | Answer | Implementation |
|----------|--------|----------------|
| Animation Control | BP handles internally | AnimStateComponent notifies AnimBP via interface |
| Movement | NavMesh AI | NPCMovementComponent uses NavSystem |
| Pooling | Yes for generic NPCs | Optional pool per archetype |
| Interaction | Yes, tier promotion | V2 tier for interaction mode |

---

## Next Steps

Ready to proceed with implementation. Shall I:

1. **Start coding Phase 3.1** (Core Infrastructure - types, interfaces)
2. **Create a more detailed class-by-class specification**
3. **Discuss any specific aspect in more detail**
