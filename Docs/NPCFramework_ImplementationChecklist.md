# NPCFramework Implementation Checklist

## Overview

This checklist provides a step-by-step implementation guide with dependencies clearly marked. Tasks should be completed in order within each phase, though some parallel work is possible where noted.

---

## Legend

- ⬜ Not started
- 🔄 In progress
- ✅ Completed
- 🔗 Has dependencies (see notes)
- 🔀 Can be parallelized

---

## Phase 0: Plugin Scaffolding

### 0.1 Create Plugin Structure
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 0.1.1 | Create `Plugins/NPCFramework/` directory | ✅ | None | |
| 0.1.2 | Create `NPCFramework.uplugin` | ✅ | 0.1.1 | |
| 0.1.3 | Create `Source/NPCFramework/` directory structure | ✅ | 0.1.1 | |
| 0.1.4 | Create `NPCFramework.Build.cs` | ✅ | 0.1.3 | |
| 0.1.5 | Create `NPCFrameworkModule.h/cpp` | ✅ | 0.1.4 | |
| 0.1.6 | Create `Source/NPCFrameworkEditor/` directory | ✅ | 0.1.1 | 🔀 |
| 0.1.7 | Create `NPCFrameworkEditor.Build.cs` | ✅ | 0.1.6 | |
| 0.1.8 | Create `NPCFrameworkEditorModule.h/cpp` | ✅ | 0.1.7 | |
| 0.1.9 | Enable plugin in project `.uproject` | ✅ | 0.1.5 | |
| 0.1.10 | Verify plugin loads in editor | ✅ | 0.1.9 | |

---

## Phase 1: Time System (Foundation)

### 1.1 Time Interface
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 1.1.1 | Create `GameClockTypes.h` with delegates | ✅ | 0.1.10 | FOnMinuteChanged, FOnHourChanged, FOnDayChanged, FOnSeasonChanged, FOnTimePauseStateChanged, FGameDateTime, FGameClockConfig |
| 1.1.2 | Create `INPCTimeSource.h` interface | ✅ | 1.1.1 | Full interface with time queries, state, and events |
| 1.1.3 | Define all interface methods | ✅ | 1.1.2 | GetGameTimeSeconds, GetTimeOfDayNormalized, GetCurrentMinute/Hour/Day/Season/Year, IsPaused, GetTimeScale |

### 1.2 Default Time Implementation
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 1.2.1 | Create `GameClockSubsystem.h` | ✅ | 1.1.3 | UWorldSubsystem + FTickableGameObject + INPCTimeSource |
| 1.2.2 | Implement time state variables | ✅ | 1.2.1 | FGameClockConfig, FGameDateTime, AccumulatedMinutes, TotalGameTimeSeconds, PauseReasons |
| 1.2.3 | Implement `Tick()` with accumulator | ✅ | 1.2.2 | Minute-stepped time with fractional accumulator |
| 1.2.4 | Implement minute/hour/day advancement | ✅ | 1.2.3 | AdvanceOneMinute() with proper overflow handling |
| 1.2.5 | Implement event broadcasting | ✅ | 1.2.4 | BroadcastMinuteBoundary, BroadcastHourBoundary, BroadcastDayBoundary, BroadcastSeasonBoundary |
| 1.2.6 | Implement `PauseTime()`/`ResumeTime()` | ✅ | 1.2.5 | TSet<FName> PauseReasons for multi-system pause support |
| 1.2.7 | Implement `AdvanceTime()` | ✅ | 1.2.5 | Fires all boundary events, broadcasts FOnTimeSkipped |
| 1.2.8 | Implement `SkipToTime()` | ✅ | 1.2.5 | Handles wrap-around to next day |
| 1.2.9 | Implement `SkipToNextDay()` | ✅ | 1.2.5 | Skips to DayStartHour of next day |
| 1.2.10 | Create `GameClockSubsystem.cpp` | ✅ | 1.2.9 | Full implementation with save/load support |

### 1.3 Settings
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 1.3.1 | Create `NPCFrameworkSettings.h` | ✅ | 1.1.3 | 🔀 UDeveloperSettings for Project Settings integration |
| 1.3.2 | Add time configuration properties | ✅ | 1.3.1 | DefaultClockConfig, StartingDateTime |
| 1.3.3 | Add custom time source class property | ✅ | 1.3.2 | bUseBuiltInGameClock, CustomTimeSourceClass |
| 1.3.4 | Create `NPCFrameworkSettings.cpp` | ✅ | 1.3.3 | Default paths, static accessors |
| 1.3.5 | Register settings in module startup | ✅ | 1.3.4 | Auto-registered via UDeveloperSettings |

### 1.4 Time System Testing
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 1.4.1 | Test time advancement in PIE | ⬜ | 1.2.10, 1.3.5 | |
| 1.4.2 | Test pause/resume functionality | ⬜ | 1.4.1 | |
| 1.4.3 | Test time skip functionality | ⬜ | 1.4.2 | |
| 1.4.4 | Test event broadcasting | ⬜ | 1.4.3 | |
| 1.4.5 | Test custom time source injection | ⬜ | 1.4.4 | |

---

## Phase 2: NPC Data Model

### 2.1 Core Types
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 2.1.1 | Create `NPCExistenceTypes.h` | ⬜ | 1.4.5 | |
| 2.1.2 | Define `ENPCSegmentType` enum | ⬜ | 2.1.1 | |
| 2.1.3 | Define `ENPCExistenceTier` enum | ⬜ | 2.1.1 | |
| 2.1.4 | Define `ENPCEventType` enum | ⬜ | 2.1.1 | |
| 2.1.5 | Define `FNPCPlanSegment` struct | ⬜ | 2.1.2 | |
| 2.1.6 | Define `FNPCPlan` struct | ⬜ | 2.1.5 | |
| 2.1.7 | Define `FNPCRecord` struct | ⬜ | 2.1.6 | |
| 2.1.8 | Define `FNPCEvent` struct | ⬜ | 2.1.4 | |
| 2.1.9 | Add SaveGame specifiers to FNPCRecord | ⬜ | 2.1.7 | |

### 2.2 NPC Definition Asset
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 2.2.1 | Create `NPCDefinition.h` | ⬜ | 2.1.9 | |
| 2.2.2 | Inherit from `UPrimaryDataAsset` | ⬜ | 2.2.1 | |
| 2.2.3 | Add identity properties | ⬜ | 2.2.2 | |
| 2.2.4 | Add data handle properties | ⬜ | 2.2.3 | |
| 2.2.5 | Add schedule/anchor references | ⬜ | 2.2.4 | |
| 2.2.6 | Implement `GetPrimaryAssetId()` | ⬜ | 2.2.5 | |
| 2.2.7 | Create `NPCDefinition.cpp` | ⬜ | 2.2.6 | |

### 2.3 Schedule Asset
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 2.3.1 | Create `NPCScheduleAsset.h` | ⬜ | 2.1.9 | 🔀 |
| 2.3.2 | Define `FNPCScheduleEntry` struct | ⬜ | 2.3.1 | |
| 2.3.3 | Add time range properties | ⬜ | 2.3.2 | |
| 2.3.4 | Add activity type and references | ⬜ | 2.3.3 | |
| 2.3.5 | Add condition properties | ⬜ | 2.3.4 | |
| 2.3.6 | Implement `GetEntryForTime()` | ⬜ | 2.3.5 | |
| 2.3.7 | Create `NPCScheduleAsset.cpp` | ⬜ | 2.3.6 | |

### 2.4 Route Asset
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 2.4.1 | Create `NPCRouteAsset.h` | ⬜ | 2.1.9 | 🔀 |
| 2.4.2 | Define `FNPCRouteWaypoint` struct | ⬜ | 2.4.1 | |
| 2.4.3 | Add waypoint array property | ⬜ | 2.4.2 | |
| 2.4.4 | Implement `EvaluateAtDistance()` | ⬜ | 2.4.3 | |
| 2.4.5 | Implement `GetTotalLength()` | ⬜ | 2.4.4 | |
| 2.4.6 | Create `NPCRouteAsset.cpp` | ⬜ | 2.4.5 | |

### 2.5 Anchor Actor
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 2.5.1 | Create `NPCAnchorActor.h` | ⬜ | 2.1.9 | 🔀 |
| 2.5.2 | Define `ENPCAnchorType` enum | ⬜ | 2.5.1 | |
| 2.5.3 | Add anchor properties | ⬜ | 2.5.2 | |
| 2.5.4 | Implement `BeginPlay()` registration | ⬜ | 2.5.3 | |
| 2.5.5 | Implement `EndPlay()` unregistration | ⬜ | 2.5.4 | |
| 2.5.6 | Create `NPCAnchorActor.cpp` | ⬜ | 2.5.5 | |

---

## Phase 3: Existence Subsystem

### 3.1 Spatial Hash
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 3.1.1 | Create `NPCSpatialHash.h` | ⬜ | 2.5.6 | |
| 3.1.2 | Define cell size and hash function | ⬜ | 3.1.1 | |
| 3.1.3 | Implement `Insert()` | ⬜ | 3.1.2 | |
| 3.1.4 | Implement `Remove()` | ⬜ | 3.1.3 | |
| 3.1.5 | Implement `Update()` | ⬜ | 3.1.4 | |
| 3.1.6 | Implement `QueryRadius()` | ⬜ | 3.1.5 | |
| 3.1.7 | Create `NPCSpatialHash.cpp` | ⬜ | 3.1.6 | |

### 3.2 Existence Subsystem Core
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 3.2.1 | Create `NPCExistenceSubsystem.h` | ⬜ | 3.1.7 | |
| 3.2.2 | Add data storage maps | ⬜ | 3.2.1 | |
| 3.2.3 | Add event heap array | ⬜ | 3.2.2 | |
| 3.2.4 | Add spatial hash member | ⬜ | 3.2.3 | |
| 3.2.5 | Add time source reference | ⬜ | 3.2.4 | |
| 3.2.6 | Implement `Initialize()` | ⬜ | 3.2.5 | |
| 3.2.7 | Implement `Deinitialize()` | ⬜ | 3.2.6 | |
| 3.2.8 | Implement asset loading via Asset Manager | ⬜ | 3.2.7 | |

### 3.3 Transform Evaluation
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 3.3.1 | Implement `EvaluateTransformAtTime()` | ⬜ | 3.2.8 | |
| 3.3.2 | Implement `EvaluateSegmentTransform()` | ⬜ | 3.3.1 | |
| 3.3.3 | Handle `IdleAtAnchor` segment type | ⬜ | 3.3.2 | |
| 3.3.4 | Handle `WalkRoute` segment type | ⬜ | 3.3.3 | |
| 3.3.5 | Handle `WorkLoop` segment type | ⬜ | 3.3.4 | |

### 3.4 Event Heap
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 3.4.1 | Implement heap push operation | ⬜ | 3.3.5 | |
| 3.4.2 | Implement heap pop operation | ⬜ | 3.4.1 | |
| 3.4.3 | Implement `ProcessEventHeap()` | ⬜ | 3.4.2 | |
| 3.4.4 | Implement `AdvanceNPCToSegment()` | ⬜ | 3.4.3 | |
| 3.4.5 | Implement `RebuildPlanForNPC()` | ⬜ | 3.4.4 | |
| 3.4.6 | Subscribe to time events | ⬜ | 3.4.5 | |

### 3.5 Public API
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 3.5.1 | Implement `GetNPCDefinition()` | ⬜ | 3.4.6 | |
| 3.5.2 | Implement `GetNPCStateFlag()` | ⬜ | 3.5.1 | |
| 3.5.3 | Implement `SetNPCStateFlag()` | ⬜ | 3.5.2 | |
| 3.5.4 | Implement `GetNPCsInRadius()` | ⬜ | 3.5.3 | |
| 3.5.5 | Implement `GetNPCsInDistrict()` | ⬜ | 3.5.4 | |
| 3.5.6 | Implement `InvalidatePlanForNPC()` | ⬜ | 3.5.5 | |
| 3.5.7 | Implement `NotifyQuestStageChanged()` | ⬜ | 3.5.6 | |

### 3.6 Save/Load
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 3.6.1 | Implement `GetAllRecordsForSave()` | ⬜ | 3.5.7 | |
| 3.6.2 | Implement `LoadRecordsFromSave()` | ⬜ | 3.6.1 | |
| 3.6.3 | Rebuild event heap on load | ⬜ | 3.6.2 | |
| 3.6.4 | Rebuild spatial hash on load | ⬜ | 3.6.3 | |

### 3.7 Create Implementation File
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 3.7.1 | Create `NPCExistenceSubsystem.cpp` | ⬜ | 3.6.4 | |

### 3.8 Existence Testing
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 3.8.1 | Create test NPC definition assets | ⬜ | 3.7.1 | |
| 3.8.2 | Create test schedule assets | ⬜ | 3.8.1 | |
| 3.8.3 | Place test anchors in level | ⬜ | 3.8.2 | |
| 3.8.4 | Test transform evaluation | ⬜ | 3.8.3 | |
| 3.8.5 | Test event heap processing | ⬜ | 3.8.4 | |
| 3.8.6 | Test spatial queries | ⬜ | 3.8.5 | |
| 3.8.7 | Profile: verify no O(N) loops | ⬜ | 3.8.6 | |

---

## Phase 4: Visual System

### 4.1 Visual Types
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 4.1.1 | Create `NPCVisualTypes.h` | ⬜ | 3.8.7 | |
| 4.1.2 | Define `ENPCVisualTier` enum | ⬜ | 4.1.1 | |

### 4.2 Visual Archetype Asset
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 4.2.1 | Create `NPCVisualArchetype.h` | ⬜ | 4.1.2 | |
| 4.2.2 | Add V1 tier properties | ⬜ | 4.2.1 | |
| 4.2.3 | Add V2 tier properties | ⬜ | 4.2.2 | |
| 4.2.4 | Add V3 tier properties | ⬜ | 4.2.3 | |
| 4.2.5 | Add distance thresholds | ⬜ | 4.2.4 | |
| 4.2.6 | Create `NPCVisualArchetype.cpp` | ⬜ | 4.2.5 | |

### 4.3 Interfaces
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 4.3.1 | Create `NPCTalkable.h` | ⬜ | 4.2.6 | 🔀 |
| 4.3.2 | Create `NPCQuestProvider.h` | ⬜ | 4.2.6 | 🔀 |
| 4.3.3 | Create `NPCDialogueProvider.h` | ⬜ | 4.2.6 | 🔀 |
| 4.3.4 | Create `NPCShopProvider.h` | ⬜ | 4.2.6 | 🔀 |

### 4.4 NPC Actor Classes
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 4.4.1 | Create `ProxyNPC.h` | ⬜ | 4.3.1 | |
| 4.4.2 | Add skeletal mesh component | ⬜ | 4.4.1 | |
| 4.4.3 | Implement `InitializeForNPC()` | ⬜ | 4.4.2 | |
| 4.4.4 | Implement `ReturnToPool()` | ⬜ | 4.4.3 | |
| 4.4.5 | Create `ProxyNPC.cpp` | ⬜ | 4.4.4 | |
| 4.4.6 | Create `InteractiveNPC.h` | ⬜ | 4.4.5 | |
| 4.4.7 | Inherit from ACharacter | ⬜ | 4.4.6 | |
| 4.4.8 | Implement INPCTalkable | ⬜ | 4.4.7 | |
| 4.4.9 | Add component slots | ⬜ | 4.4.8 | |
| 4.4.10 | Create `InteractiveNPC.cpp` | ⬜ | 4.4.9 | |
| 4.4.11 | Create `HighFidelityNPC.h` | ⬜ | 4.4.10 | |
| 4.4.12 | Inherit from AInteractiveNPC | ⬜ | 4.4.11 | |
| 4.4.13 | Add groom component | ⬜ | 4.4.12 | |
| 4.4.14 | Create `HighFidelityNPC.cpp` | ⬜ | 4.4.13 | |

### 4.5 Components
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 4.5.1 | Create `NPCDialogueComponent.h/cpp` | ⬜ | 4.4.14 | 🔀 |
| 4.5.2 | Create `NPCShopComponent.h/cpp` | ⬜ | 4.4.14 | 🔀 |
| 4.5.3 | Create `NPCQuestComponent.h/cpp` | ⬜ | 4.4.14 | 🔀 |

### 4.6 Visual Subsystem
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 4.6.1 | Create `NPCVisualSubsystem.h` | ⬜ | 4.5.3 | |
| 4.6.2 | Add pool arrays | ⬜ | 4.6.1 | |
| 4.6.3 | Add active visuals map | ⬜ | 4.6.2 | |
| 4.6.4 | Implement `Initialize()` with pool creation | ⬜ | 4.6.3 | |
| 4.6.5 | Implement `AcquireFromPool()` | ⬜ | 4.6.4 | |
| 4.6.6 | Implement `ReturnToPool()` | ⬜ | 4.6.5 | |
| 4.6.7 | Implement `EnsureVisualTier()` | ⬜ | 4.6.6 | |
| 4.6.8 | Implement `ReleaseVisual()` | ⬜ | 4.6.7 | |
| 4.6.9 | Implement `PromoteNPC()` | ⬜ | 4.6.8 | |
| 4.6.10 | Implement `DemoteNPC()` | ⬜ | 4.6.9 | |
| 4.6.11 | Implement `UpdateTierForDistance()` | ⬜ | 4.6.10 | |
| 4.6.12 | Implement `EvaluateAllTiers()` | ⬜ | 4.6.11 | |
| 4.6.13 | Add timer for tier evaluation | ⬜ | 4.6.12 | |
| 4.6.14 | Implement `OnPlayerInteract()` | ⬜ | 4.6.13 | |
| 4.6.15 | Create `NPCVisualSubsystem.cpp` | ⬜ | 4.6.14 | |

### 4.7 Visual Testing
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 4.7.1 | Create test visual archetype assets | ⬜ | 4.6.15 | |
| 4.7.2 | Test pool acquisition/release | ⬜ | 4.7.1 | |
| 4.7.3 | Test tier promotion/demotion | ⬜ | 4.7.2 | |
| 4.7.4 | Test hysteresis thresholds | ⬜ | 4.7.3 | |
| 4.7.5 | Test interaction flow | ⬜ | 4.7.4 | |
| 4.7.6 | Profile: verify bounded active count | ⬜ | 4.7.5 | |

---

## Phase 5: Editor Tools

### 5.1 ID Generator
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 5.1.1 | Create `NPCIdGenerator.h/cpp` | ⬜ | 4.7.6 | |
| 5.1.2 | Implement GUID generation | ⬜ | 5.1.1 | |
| 5.1.3 | Add editor utility button | ⬜ | 5.1.2 | |
| 5.1.4 | Implement batch ID generation | ⬜ | 5.1.3 | |

### 5.2 Asset Validator
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 5.2.1 | Create `NPCDefinitionValidator.h/cpp` | ⬜ | 5.1.4 | |
| 5.2.2 | Validate duplicate IDs | ⬜ | 5.2.1 | |
| 5.2.3 | Validate DataTable handles | ⬜ | 5.2.2 | |
| 5.2.4 | Validate anchor references | ⬜ | 5.2.3 | |
| 5.2.5 | Register as asset validator | ⬜ | 5.2.4 | |

### 5.3 Custom Editor UI
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 5.3.1 | Create schedule entry customization | ⬜ | 5.2.5 | Optional |
| 5.3.2 | Create anchor visualizer | ⬜ | 5.3.1 | Optional |

---

## Phase 6: Integration & Polish

### 6.1 Asset Manager Setup
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 6.1.1 | Add Primary Asset Type configs | ⬜ | 5.2.5 | |
| 6.1.2 | Test asset discovery | ⬜ | 6.1.1 | |
| 6.1.3 | Test async loading | ⬜ | 6.1.2 | |

### 6.2 Documentation
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 6.2.1 | Add code comments | ⬜ | 6.1.3 | |
| 6.2.2 | Create example content | ⬜ | 6.2.1 | |
| 6.2.3 | Write integration guide | ⬜ | 6.2.2 | |

### 6.3 Final Testing
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 6.3.1 | Test with 100 NPCs | ⬜ | 6.2.3 | |
| 6.3.2 | Test with 500 NPCs | ⬜ | 6.3.1 | |
| 6.3.3 | Test with 1000 NPCs | ⬜ | 6.3.2 | |
| 6.3.4 | Test save/load cycle | ⬜ | 6.3.3 | |
| 6.3.5 | Test packaged build | ⬜ | 6.3.4 | |
| 6.3.6 | Performance profiling | ⬜ | 6.3.5 | |

### 6.4 Release
| # | Task | Status | Dependencies | Notes |
|---|------|--------|--------------|-------|
| 6.4.1 | Version bump to 0.1.0 | ⬜ | 6.3.6 | |
| 6.4.2 | Create release notes | ⬜ | 6.4.1 | |
| 6.4.3 | Tag release | ⬜ | 6.4.2 | |

---

## Dependency Graph

```mermaid
flowchart TD
    P0[Phase 0: Plugin Scaffolding] --> P1[Phase 1: Time System]
    P1 --> P2[Phase 2: Data Model]
    P2 --> P3[Phase 3: Existence Subsystem]
    P3 --> P4[Phase 4: Visual System]
    P4 --> P5[Phase 5: Editor Tools]
    P5 --> P6[Phase 6: Integration]
    
    subgraph P2Detail[Phase 2 Parallel Tasks]
        P2A[NPC Definition]
        P2B[Schedule Asset]
        P2C[Route Asset]
        P2D[Anchor Actor]
    end
    
    P1 --> P2A
    P1 --> P2B
    P1 --> P2C
    P1 --> P2D
    
    P2A --> P3
    P2B --> P3
    P2C --> P3
    P2D --> P3
```

---

## Estimated Time

| Phase | Estimated Hours | Notes |
|-------|-----------------|-------|
| Phase 0 | 2-4 | Plugin scaffolding |
| Phase 1 | 8-12 | Time system |
| Phase 2 | 12-16 | Data model |
| Phase 3 | 20-30 | Existence subsystem |
| Phase 4 | 20-30 | Visual system |
| Phase 5 | 8-12 | Editor tools |
| Phase 6 | 12-20 | Integration & testing |
| **Total** | **82-124** | ~2-3 weeks full-time |

---

## Risk Areas

1. **Event Heap Performance** - Ensure heap operations are O(log N)
2. **Spatial Hash Accuracy** - Test edge cases at cell boundaries
3. **Pool Exhaustion** - Handle gracefully when pools are empty
4. **Asset Loading** - Async loading may cause frame hitches
5. **Save Data Size** - 1000 NPCs × FNPCRecord size

---

## Milestones

| Milestone | Completion Criteria |
|-----------|---------------------|
| M1: Foundation | Plugin loads, time system works |
| M2: Data Model | All assets can be created and loaded |
| M3: Existence | NPCs have computed transforms, no ticking |
| M4: Visuals | NPCs spawn/despawn with tier system |
| M5: Integration | Full system works with 500+ NPCs |
| M6: Release | Packaged build passes all tests |

