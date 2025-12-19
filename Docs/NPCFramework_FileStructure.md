# NPCFramework Plugin File Structure

## Complete Directory Layout

```
Plugins/
└── NPCFramework/
    ├── NPCFramework.uplugin
    ├── Resources/
    │   └── Icon128.png
    │
    ├── Source/
    │   ├── NPCFramework/                          # Runtime Module
    │   │   ├── NPCFramework.Build.cs
    │   │   │
    │   │   ├── Public/
    │   │   │   ├── NPCFramework.h                 # Module API header
    │   │   │   │
    │   │   │   ├── Time/
    │   │   │   │   ├── INPCTimeSource.h           # Time provider interface
    │   │   │   │   ├── GameClockSubsystem.h       # Default time implementation
    │   │   │   │   └── GameClockTypes.h           # Time-related enums/structs
    │   │   │   │
    │   │   │   ├── Data/
    │   │   │   │   ├── NPCDefinition.h            # NPC definition asset
    │   │   │   │   ├── NPCScheduleAsset.h         # Schedule data asset
    │   │   │   │   ├── NPCRouteAsset.h            # Route/waypoint asset
    │   │   │   │   └── NPCVisualArchetype.h       # Visual mapping asset
    │   │   │   │
    │   │   │   ├── Existence/
    │   │   │   │   ├── NPCExistenceSubsystem.h    # Main existence subsystem
    │   │   │   │   ├── NPCExistenceTypes.h        # Records, plans, events
    │   │   │   │   ├── NPCAnchorActor.h           # World anchor actor
    │   │   │   │   └── NPCSpatialHash.h           # Spatial partitioning
    │   │   │   │
    │   │   │   ├── Visuals/
    │   │   │   │   ├── NPCVisualSubsystem.h       # Visual spawning subsystem
    │   │   │   │   ├── NPCVisualTypes.h           # Visual tier enums
    │   │   │   │   ├── ProxyNPC.h                 # V1 tier actor
    │   │   │   │   ├── InteractiveNPC.h           # V2 tier actor
    │   │   │   │   └── HighFidelityNPC.h          # V3 tier actor
    │   │   │   │
    │   │   │   ├── Components/
    │   │   │   │   ├── NPCDialogueComponent.h     # Dialogue handling
    │   │   │   │   ├── NPCShopComponent.h         # Shop handling
    │   │   │   │   └── NPCQuestComponent.h        # Quest handling
    │   │   │   │
    │   │   │   ├── Interfaces/
    │   │   │   │   ├── NPCTalkable.h              # Talkable NPC interface
    │   │   │   │   ├── NPCQuestProvider.h         # Quest system interface
    │   │   │   │   ├── NPCDialogueProvider.h      # Dialogue system interface
    │   │   │   │   └── NPCShopProvider.h          # Shop system interface
    │   │   │   │
    │   │   │   └── Settings/
    │   │   │       └── NPCFrameworkSettings.h     # Plugin configuration
    │   │   │
    │   │   └── Private/
    │   │       ├── NPCFrameworkModule.cpp         # Module implementation
    │   │       │
    │   │       ├── Time/
    │   │       │   └── GameClockSubsystem.cpp
    │   │       │
    │   │       ├── Data/
    │   │       │   ├── NPCDefinition.cpp
    │   │       │   ├── NPCScheduleAsset.cpp
    │   │       │   ├── NPCRouteAsset.cpp
    │   │       │   └── NPCVisualArchetype.cpp
    │   │       │
    │   │       ├── Existence/
    │   │       │   ├── NPCExistenceSubsystem.cpp
    │   │       │   ├── NPCAnchorActor.cpp
    │   │       │   └── NPCSpatialHash.cpp
    │   │       │
    │   │       ├── Visuals/
    │   │       │   ├── NPCVisualSubsystem.cpp
    │   │       │   ├── ProxyNPC.cpp
    │   │       │   ├── InteractiveNPC.cpp
    │   │       │   └── HighFidelityNPC.cpp
    │   │       │
    │   │       ├── Components/
    │   │       │   ├── NPCDialogueComponent.cpp
    │   │       │   ├── NPCShopComponent.cpp
    │   │       │   └── NPCQuestComponent.cpp
    │   │       │
    │   │       └── Settings/
    │   │           └── NPCFrameworkSettings.cpp
    │   │
    │   └── NPCFrameworkEditor/                    # Editor Module
    │       ├── NPCFrameworkEditor.Build.cs
    │       │
    │       ├── Public/
    │       │   └── NPCFrameworkEditor.h           # Editor module header
    │       │
    │       └── Private/
    │           ├── NPCFrameworkEditorModule.cpp   # Editor module impl
    │           ├── NPCIdGenerator.h/.cpp          # GUID generation utility
    │           ├── NPCDefinitionValidator.h/.cpp  # Asset validation
    │           ├── NPCScheduleEditorCustomization.h/.cpp  # Custom details panel
    │           └── NPCAnchorVisualizer.h/.cpp     # Editor visualization
    │
    └── Content/                                   # Optional sample content
        └── Examples/
            ├── ExampleNPCDefinition.uasset
            ├── ExampleSchedule.uasset
            └── ExampleRoute.uasset
```

---

## File Descriptions

### Runtime Module Files

#### Core Module
| File | Purpose |
|------|---------|
| `NPCFramework.Build.cs` | Module build rules, dependencies |
| `NPCFramework.h` | Public API header, module exports |
| `NPCFrameworkModule.cpp` | Module startup/shutdown |

#### Time System
| File | Purpose |
|------|---------|
| `INPCTimeSource.h` | Abstract interface for time providers |
| `GameClockSubsystem.h/cpp` | Default Stardew-style time implementation |
| `GameClockTypes.h` | `FOnMinuteChanged`, `FOnHourChanged`, etc. |

#### Data Assets
| File | Purpose |
|------|---------|
| `NPCDefinition.h/cpp` | Primary data asset for NPC identity |
| `NPCScheduleAsset.h/cpp` | Daily schedule entries |
| `NPCRouteAsset.h/cpp` | Waypoint-based routes |
| `NPCVisualArchetype.h/cpp` | Visual tier mappings |

#### Existence System
| File | Purpose |
|------|---------|
| `NPCExistenceSubsystem.h/cpp` | Core existence management |
| `NPCExistenceTypes.h` | `FNPCRecord`, `FNPCPlan`, `FNPCEvent` |
| `NPCAnchorActor.h/cpp` | World-placed anchor points |
| `NPCSpatialHash.h/cpp` | Spatial partitioning for queries |

#### Visual System
| File | Purpose |
|------|---------|
| `NPCVisualSubsystem.h/cpp` | Visual spawning and pooling |
| `NPCVisualTypes.h` | `ENPCVisualTier` enum |
| `ProxyNPC.h/cpp` | V1 tier cheap skeletal actor |
| `InteractiveNPC.h/cpp` | V2 tier full interaction actor |
| `HighFidelityNPC.h/cpp` | V3 tier cinematic actor |

#### Components
| File | Purpose |
|------|---------|
| `NPCDialogueComponent.h/cpp` | Dialogue initiation and state |
| `NPCShopComponent.h/cpp` | Shop interaction handling |
| `NPCQuestComponent.h/cpp` | Quest state queries |

#### Interfaces
| File | Purpose |
|------|---------|
| `NPCTalkable.h` | Interface for talkable actors |
| `NPCQuestProvider.h` | Interface for quest system integration |
| `NPCDialogueProvider.h` | Interface for dialogue system integration |
| `NPCShopProvider.h` | Interface for shop system integration |

#### Settings
| File | Purpose |
|------|---------|
| `NPCFrameworkSettings.h/cpp` | `UDeveloperSettings` for configuration |

### Editor Module Files

| File | Purpose |
|------|---------|
| `NPCFrameworkEditor.Build.cs` | Editor module build rules |
| `NPCFrameworkEditorModule.cpp` | Editor module startup |
| `NPCIdGenerator.h/cpp` | Auto-generate missing GUIDs |
| `NPCDefinitionValidator.h/cpp` | Validate asset references |
| `NPCScheduleEditorCustomization.h/cpp` | Custom property editor |
| `NPCAnchorVisualizer.h/cpp` | Draw anchors in editor viewport |

---

## Game Project Content Structure

When using the plugin, the game project should organize NPC content as follows:

```
Content/
└── NPC/
    ├── Definitions/                    # UNPCDefinition assets
    │   ├── Villagers/
    │   │   ├── DA_NPC_Blacksmith.uasset
    │   │   ├── DA_NPC_Baker.uasset
    │   │   └── DA_NPC_Mayor.uasset
    │   ├── Merchants/
    │   │   ├── DA_NPC_GeneralStore.uasset
    │   │   └── DA_NPC_Innkeeper.uasset
    │   └── QuestGivers/
    │       └── DA_NPC_Adventurer.uasset
    │
    ├── Schedules/                      # UNPCScheduleAsset assets
    │   ├── SCH_Blacksmith.uasset
    │   ├── SCH_Baker.uasset
    │   ├── SCH_GeneralMerchant.uasset
    │   └── SCH_Default.uasset
    │
    ├── Routes/                         # UNPCRouteAsset assets
    │   ├── RT_TownSquare_ToBlacksmith.uasset
    │   ├── RT_Blacksmith_ToTavern.uasset
    │   └── RT_MarketLoop.uasset
    │
    ├── VisualArchetypes/               # UNPCVisualArchetype assets
    │   ├── VA_MaleVillager.uasset
    │   ├── VA_FemaleVillager.uasset
    │   ├── VA_Merchant.uasset
    │   └── VA_Noble.uasset
    │
    ├── DataTables/                     # DataTables for lookups
    │   ├── DT_Dialogue.uasset
    │   ├── DT_Quest.uasset
    │   └── DT_Shop.uasset
    │
    └── Meshes/                         # Skeletal meshes for NPCs
        ├── Proxy/                      # V1 tier meshes
        │   ├── SK_ProxyMale.uasset
        │   └── SK_ProxyFemale.uasset
        ├── Interactive/                # V2 tier meshes
        │   ├── SK_VillagerMale.uasset
        │   └── SK_VillagerFemale.uasset
        └── HighFidelity/               # V3 tier meshes
            └── SK_DetailedCharacter.uasset
```

---

## Asset Manager Configuration

Add to `Config/DefaultGame.ini`:

```ini
[/Script/Engine.AssetManagerSettings]
; NPC Definition assets
+PrimaryAssetTypesToScan=(PrimaryAssetType="NPCDefinition",AssetBaseClass=/Script/NPCFramework.NPCDefinition,bHasBlueprintClasses=false,bIsEditorOnly=false,Directories=((Path="/Game/NPC/Definitions")))

; NPC Schedule assets
+PrimaryAssetTypesToScan=(PrimaryAssetType="NPCSchedule",AssetBaseClass=/Script/NPCFramework.NPCScheduleAsset,bHasBlueprintClasses=false,bIsEditorOnly=false,Directories=((Path="/Game/NPC/Schedules")))

; NPC Visual Archetype assets
+PrimaryAssetTypesToScan=(PrimaryAssetType="NPCVisualArchetype",AssetBaseClass=/Script/NPCFramework.NPCVisualArchetype,bHasBlueprintClasses=false,bIsEditorOnly=false,Directories=((Path="/Game/NPC/VisualArchetypes")))

; NPC Route assets
+PrimaryAssetTypesToScan=(PrimaryAssetType="NPCRoute",AssetBaseClass=/Script/NPCFramework.NPCRouteAsset,bHasBlueprintClasses=false,bIsEditorOnly=false,Directories=((Path="/Game/NPC/Routes")))
```

---

## Build Configuration Files

### NPCFramework.Build.cs

```csharp
using UnrealBuildTool;

public class NPCFramework : ModuleRules
{
    public NPCFramework(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        
        PublicIncludePaths.AddRange(new string[]
        {
            ModuleDirectory + "/Public",
            ModuleDirectory + "/Public/Time",
            ModuleDirectory + "/Public/Data",
            ModuleDirectory + "/Public/Existence",
            ModuleDirectory + "/Public/Visuals",
            ModuleDirectory + "/Public/Components",
            ModuleDirectory + "/Public/Interfaces",
            ModuleDirectory + "/Public/Settings"
        });
        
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
        
        // Explicitly NO GameplayAbilities dependency
    }
}
```

### NPCFrameworkEditor.Build.cs

```csharp
using UnrealBuildTool;

public class NPCFrameworkEditor : ModuleRules
{
    public NPCFrameworkEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        
        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "NPCFramework"  // Runtime module
        });
        
        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "UnrealEd",
            "AssetTools",
            "EditorSubsystem",
            "PropertyEditor",
            "Slate",
            "SlateCore",
            "InputCore"
        });
    }
}
```

### NPCFramework.uplugin

```json
{
    "FileVersion": 3,
    "Version": 1,
    "VersionName": "0.1.0",
    "FriendlyName": "NPC Framework",
    "Description": "Event-driven NPC existence and visual tiering system for talkable NPCs. Supports 500-1000 NPCs with Stardew Valley-style scheduling.",
    "Category": "Gameplay",
    "CreatedBy": "Your Studio",
    "CreatedByURL": "",
    "DocsURL": "",
    "MarketplaceURL": "",
    "SupportURL": "",
    "EnabledByDefault": true,
    "CanContainContent": true,
    "IsBetaVersion": true,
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

