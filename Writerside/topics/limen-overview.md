# Limen

Limen is a runtime plugin that extends Unreal Engine's framework with common game systems. Its descriptor targets Unreal Engine 5.3, reports plugin version `1.0`, and marks the plugin as beta and experimental. It does not contain content.

## Plugin Dependencies

The plugin descriptor requires `EnhancedInput`, `LimenInteraction`, `LimenCore`, `LimenProceduralGeneration`, and `FMODStudio`.

## Modules

| Module | Type | Loading Phase | Key Dependencies |
| :--- | :--- | :--- | :--- |
| [Limen](limen-module-overview.md) | `Runtime` | `Default` | Public: `Core`, `RenderCore`; Private: `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `EnhancedInput`, `UMG`, `DeveloperSettings`, `LimenCore`, `LimenObjectives`, `LimenInteraction`, `LimenProceduralGeneration`, `LimenTools`, `LimenLevels`, `LimenLevelTransitions` |
| [LimenAI](limen-ai-overview.md) | `Runtime` | `Default` | Public: `Core`, `AIModule`; Private: `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `NavigationSystem`, `LimenCore`, `LimenDoors`, `LimenInteraction`, `Limen`, `LimenAbilitySystem` |
| [LimenAudioSettings](limen-audio-settings-overview.md) | `Runtime` | `Default` | Public: `Core`, `LimenModularSettings`; Private: `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `DeveloperSettings`, `FMODStudio`, `LimenCore`, `LimenSaveSystem`, `LimenStorage` |

<!-- TODO: verify which plugins provide LimenObjectives, LimenTools, LimenLevels and LimenLevelTransitions; Limen.uplugin does not list a plugin with any of these names -->
<!-- TODO: verify which plugins provide LimenDoors and LimenAbilitySystem; Limen.uplugin does not list a plugin or module with either name -->
<!-- TODO: verify which plugins provide LimenModularSettings, LimenSaveSystem and LimenStorage; Limen.uplugin does not list a plugin with any of these names -->

The `Limen` module provides one system, [Runtime Foundations](limen-system-runtime-foundations.md), with its own [Quick Start](limen-quickstart-runtime-foundations.md).

The `LimenAI` module provides three systems, each with its own Quick Start: [Exposure Sense](limen-ai-system-exposure-sense.md), [Movement &amp; Targeting](limen-ai-system-movement-and-targeting.md), and [Door Interaction](limen-ai-system-door-interaction.md).

The `LimenAudioSettings` module provides three systems, each with its own Quick Start: [Audio Settings Subsystem](limen-audio-settings-system-settings-subsystem.md), [Volume Levels](limen-audio-settings-system-volume-levels.md), and [Dynamic Range Compression](limen-audio-settings-system-dynamic-range-compression.md).
- [LimenGameSaves](limen-game-saves-overview.md)
- [LimenGameSettings](limen-game-settings-overview.md)
- [LimenGraphicSettings](limen-graphic-settings-overview.md)
- [LimenKeyBindSettings](limen-key-bind-settings-overview.md)
