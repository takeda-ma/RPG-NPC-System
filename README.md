# 🎭 NPC Framework for Unreal Engine

> *A schedule-driven NPC existence and visual management system for creating living, breathing game worlds.*

[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.x-blue)](https://www.unrealengine.com/)
[![License](https://img.shields.io/badge/License-MIT-green)](LICENSE)

---

## 🌟 What is This?

The **NPC Framework** is a modular Unreal Engine plugin that manages **500-1000 talkable NPCs** with:

- ⏰ **Stardew Valley-style time system** (day/night, seasons, years)
- 📅 **Schedule-driven behavior** (NPCs follow daily routines)
- 🎯 **On-demand position evaluation** (no per-NPC ticking)
- 👁️ **Distance-based visual spawning** (only render what players can see)
- 🔌 **GAS-free design** (no GameplayAbilities dependency)

Perfect for RPGs, life sims, and any game where NPCs need to feel alive!

---

## 🏗️ Architecture

```
┌─────────────────────────────────────────────────────────────────┐
│                     NPC FRAMEWORK LAYERS                         │
├─────────────────────────────────────────────────────────────────┤
│                                                                  │
│   ┌──────────────┐    ┌──────────────┐    ┌──────────────┐     │
│   │  GAME CLOCK  │───▶│  EXISTENCE   │───▶│   VISUALS    │     │
│   │  (Time)      │    │  (Where?)    │    │  (Spawn)     │     │
│   └──────────────┘    └──────────────┘    └──────────────┘     │
│                                                                  │
│   Phase 1: ✅         Phase 2: ✅         Phase 3: 🚧          │
│   Complete            Complete            In Progress           │
│                                                                  │
└─────────────────────────────────────────────────────────────────┘
```

---

## 📚 Documentation

### Getting Started

| Document | Description |
|----------|-------------|
| [📖 Designer Guide](Docs/NPCFramework_DesignerGuide.md) | Step-by-step guide for creating NPCs (includes Lykan the Blacksmith tutorial!) |
| [🛠️ Developer Guide](Docs/NPCFramework_DeveloperGuide.md) | Technical guide for extending and shipping the plugin |

### Reference

| Document | Description |
|----------|-------------|
| [📋 Implementation Plan](Docs/NPCFramework_ImplementationPlan.md) | Original design document with goals and architecture |
| [📊 Class Diagrams](Docs/NPCFramework_ClassDiagrams.md) | UML diagrams of the system |
| [📁 File Structure](Docs/NPCFramework_FileStructure.md) | Plugin directory layout |
| [🔌 Public API](Docs/NPCFramework_PublicAPI.md) | API reference for subsystems |
| [✅ Implementation Checklist](Docs/NPCFramework_ImplementationChecklist.md) | Progress tracking |

### Testing

| Document | Description |
|----------|-------------|
| [🧪 Phase 1 Testing Guide](Docs/NPCFramework_Phase1_TestingGuide.md) | Testing the Game Clock subsystem |
| [🧪 Phase 2 Testing Guide](Docs/NPCFramework_Phase2_ExistenceTestingGuide.md) | Testing the Existence subsystem |

---

## 🚀 Quick Start

### 1. Enable the Plugin

The plugin is located at `Plugins/NPCFramework/`. It should be automatically detected.

### 2. Configure Asset Manager

Add to `Config/DefaultGame.ini`:

```ini
[/Script/Engine.AssetManagerSettings]
+PrimaryAssetTypesToScan=(PrimaryAssetType="NPCDefinition",AssetBaseClass=/Script/NPCFramework.NPCDefinition,bHasBlueprintClasses=false,bIsEditorOnly=false,Directories=((Path="/Game/NPC/Definitions")))
```

### 3. Create Your First NPC

1. **Place Anchors** - Drop `NPC Anchor Actor` in your level
2. **Create Schedule** - Define daily routine in `NPC Schedule Asset`
3. **Create Definition** - Set up identity in `NPC Definition`
4. **Create Visual Archetype** - Link to your NPC Blueprint
5. **Play!** - Watch your NPC follow their schedule

See the [Designer Guide](Docs/NPCFramework_DesignerGuide.md) for a complete walkthrough.

---

## 📦 Project Structure

```
NPCSystem/
├── README.md                    # You are here!
├── NPCSystem.uproject           # Unreal project file
├── Config/                      # Project configuration
├── Content/                     # Game content
├── Docs/                        # 📚 Documentation
│   ├── NPCFramework_DesignerGuide.md
│   ├── NPCFramework_DeveloperGuide.md
│   ├── NPCFramework_ImplementationPlan.md
│   └── ...
├── Plugins/
│   └── NPCFramework/            # 🔌 The Plugin
│       ├── NPCFramework.uplugin
│       └── Source/
│           ├── NPCFramework/    # Runtime module
│           └── NPCFrameworkEditor/ # Editor module
└── Source/                      # Game-specific code
```

---

## 🎮 Features

### Phase 1: Game Clock ✅

- Configurable time scale (game minutes per real second)
- Pause/resume with reason tracking
- Time skipping (sleep, fast travel)
- Season and year progression
- Save/load support

### Phase 2: NPC Existence ✅

- Data-driven NPC definitions
- Schedule-based daily routines
- Event-driven schedule transitions (min-heap)
- Analytic position evaluation
- State flags for quest/dialogue conditions
- Spatial queries for nearby NPCs

### Phase 3: NPC Visuals 🚧

- Distance-based spawn/despawn
- Visual tier system (V0/V1/V2)
- Blueprint interfaces for NPC actors
- Animation state communication
- Actor pooling (planned)

---

## 🔧 Key Classes

| Class | Purpose |
|-------|---------|
| `UGameClockSubsystem` | Manages game time |
| `UNPCExistenceSubsystem` | Tracks NPC positions and states |
| `UNPCVisualSubsystem` | Spawns/despawns NPC actors |
| `UNPCDefinition` | NPC identity and data references |
| `UNPCScheduleAsset` | Daily routine definition |
| `UNPCVisualArchetype` | Visual configuration |
| `ANPCAnchorActor` | World location markers |

---

## 🤝 Contributing

1. Check the [Implementation Checklist](Docs/NPCFramework_ImplementationChecklist.md) for open tasks
2. Read the [Developer Guide](Docs/NPCFramework_DeveloperGuide.md) for architecture details
3. Follow Unreal Engine coding standards
4. Test your changes thoroughly

---

## 📜 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---

## 🙏 Acknowledgments

- Inspired by Stardew Valley's NPC scheduling system
- Built for the Steampunk NPC project
- Designed to be reusable across multiple game projects

---

*Made with ❤️ for game developers who want their NPCs to feel alive.*
