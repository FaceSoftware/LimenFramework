# LimenFramework

**LimenFramework** is a modular suite of Unreal Engine C++ plugins providing production-ready gameplay, UI, audio, settings, persistence, online, interaction, and procedural generation systems.

<note>
<p>This documentation targets <b>Unreal Engine 5.8</b>.</p>
</note>

## Getting Started

LimenFramework ships as six cooperating plugins, each packaged as its own `.uplugin` with one or more `Runtime` modules. Enable only the plugins your project needs:

1. Copy the required plugin folders into your project's `Plugins/` directory and enable them in your `.uproject` file.
2. Add the modules you use to `PublicDependencyModuleNames` or `PrivateDependencyModuleNames` in your target's `.Build.cs`.
3. Include the module's public headers from its `Public/` directory — every API page lists the exact module name and `#include` path.

## Plugins

### [LimenCore](limen-core-overview.md)
Foundational gameplay, framework, and UI systems: [LimenAbilitySystem](limen-ability-system-overview.md), [LimenCinematics](limen-cinematics-overview.md), [LimenGameFramework](limen-game-framework-overview.md), [LimenLevels](limen-levels-overview.md), [LimenLocomotion](limen-locomotion-overview.md), [LimenObjectives](limen-objectives-overview.md), [LimenSaveSystem](limen-save-system-overview.md), [LimenWidgets](limen-widgets-overview.md), and supporting runtime modules.

### [Limen](limen-overview.md)
Runtime player-facing configuration, saves, and AI modules: `Limen`, [LimenAI](limen-ai-overview.md), [LimenAudioSettings](limen-audio-settings-overview.md), [LimenGameSaves](limen-game-saves-overview.md), [LimenGameSettings](limen-game-settings-overview.md), [LimenGraphicSettings](limen-graphic-settings-overview.md), and [LimenKeyBindSettings](limen-key-bind-settings-overview.md).

### [LimenInteraction](limen-interaction-overview.md)
World interaction and item systems: [LimenInteraction](limen-interaction-module-overview.md), [LimenArchives](limen-archives-overview.md), [LimenDoors](limen-doors-overview.md), [LimenNotes](limen-notes-overview.md), [LimenTools](limen-tools-overview.md), and [LimenWeapons](limen-weapons-overview.md).

### [LimenOnline](limen-online-overview.md)
Multiplayer and external service integration: [LimenOnline](limen-online-module-overview.md), [LimenBackend](limen-backend-overview.md), [LimenOnlineChat](limen-online-chat-overview.md), and [LimenOnlineManager](limen-online-manager-overview.md).

### [LimenFMOD](limen-fmod-overview.md)
FMOD Studio audio integration via [LimenFMOD](limen-fmod-module-overview.md).

### [LimenProceduralGeneration](limen-procedural-generation-overview.md)
Runtime map and mesh generation: [LimenProceduralGeneration](limen-procedural-generation-module-overview.md), [ProceduralMaps](procedural-maps-overview.md), and [ProceduralMesh](procedural-mesh-overview.md).

## Where to Start

| If you want to… | Start here |
| :--- | :--- |
| Build abilities, attributes, and combat systems | [LimenAbilitySystem](limen-ability-system-overview.md) |
| Add AI perception, movement, and door interaction | [LimenAI](limen-ai-overview.md) |
| Configure audio, graphics, keybinds, or gameplay settings | [LimenAudioSettings](limen-audio-settings-overview.md), [LimenGraphicSettings](limen-graphic-settings-overview.md), [LimenKeyBindSettings](limen-key-bind-settings-overview.md) |
| Serialize and manage save slots | [LimenSaveSystem](limen-save-system-overview.md) and [LimenGameSaves](limen-game-saves-overview.md) |
| Let players interact with doors, tools, weapons, notes, and archives | [LimenInteraction](limen-interaction-overview.md) |
| Integrate lobbies, chat, or backend bridges | [LimenOnline](limen-online-overview.md) |
| Integrate FMOD audio volumes | [LimenFMOD](limen-fmod-overview.md) |
| Generate maps or meshes procedurally | [LimenProceduralGeneration](limen-procedural-generation-overview.md) |

## How This Documentation Is Organized

Follow **plugin hub → module overview → system page → Quick Start → API Reference**, or jump straight to a symbol using the search bar:

| Topic type | What it covers |
| :--- | :--- |
| **Module overview** | Purpose, module type, loading phase, and key dependencies. |
| **Systems** | Architecture, ownership/lifecycle, data flow, and extension points for each subsystem. |
| **Quick Start** | Step-by-step setup with complete C++ examples, verification checks, and common pitfalls. |
| **API Reference** | One page per public class, struct, interface, or enum with module, `#include`, reflection, and implementation-traced behavior. |

Code examples target C++ `Public/` headers; Blueprint-specific usage and restrictions are noted where applicable.

## Feedback

Found an inaccuracy, missing detail, or broken link? Open an issue in the [LimenFramework issue tracker](https://github.com/FaceSoftware/LimenFramework/issues) — this documentation is maintained alongside and verified against the plugin source code.