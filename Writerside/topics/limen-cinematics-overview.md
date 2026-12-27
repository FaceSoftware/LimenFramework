# LimenCinematics

 | |
 :--- | :--- |
 **Plugin** | `LimenCore` |
 **Module** | `LimenCinematics` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Public Dependencies** | `Core`, `CoreUObject`, `MovieScene`, `Engine`, `LevelSequence`, `LimenCore`, `LimenSaveSystem` |
 **Private Dependencies** | `Slate`, `SlateCore`, `LimenWidgets` |

## Overview

`LimenCinematics` provides three runtime building blocks for cinematic moments:

- An abstract camera actor that takes over a player's view, suppresses player control, and gives both back.
- A trigger volume that plays a Level Sequence on overlap and persists whether it has fired.
- An actor component that loads a soft-referenced Level Sequence and controls its playback.

The three systems do not reference each other. Use any of them on its own, or combine them from your own code.

The module class, `FLimenCinematicsModule`, has empty `StartupModule()` and `ShutdownModule()` implementations. The module declares no subsystems, developer settings, Gameplay Tags, log categories, or console commands.

## Choosing a System

 Need | System |
 :--- | :--- |
 Show the view from a camera that you control in gameplay code, with blends in and out | [Cinematic View Target](limen-cinematics-system-cinematic-view-target.md) |
 Play a Level Sequence when an actor walks into a volume, and remember it in save data | [Level Sequence Trigger](limen-cinematics-system-level-sequence-trigger.md) |
 Attach on-demand sequence playback to any actor, with the asset referenced softly | [Dynamic Level Sequence](limen-cinematics-system-dynamic-level-sequence.md) |

## Systems

- [Cinematic View Target](limen-cinematics-system-cinematic-view-target.md) — `ALimenCinematicActor`
- [Level Sequence Trigger](limen-cinematics-system-level-sequence-trigger.md) — `ALimenLevelSequenceTrigger`
- [Dynamic Level Sequence](limen-cinematics-system-dynamic-level-sequence.md) — `ULimenDynamicLevelSequenceComponent`

## Quick Start

- [Cinematic View Target](limen-cinematics-quickstart-cinematic-view-target.md)
- [Level Sequence Trigger](limen-cinematics-quickstart-level-sequence-trigger.md)
- [Dynamic Level Sequence](limen-cinematics-quickstart-dynamic-level-sequence.md)

## API Reference

 Type | Kind | Header | Page |
 :--- | :--- | :--- | :--- |
 `ALimenCinematicActor` | Abstract actor | `Actors/LimenCinematicActor.h` | [API](limen-cinematics-api-a-limen-cinematic-actor.md) |
 `ALimenLevelSequenceTrigger` | Actor | `Actors/LimenLevelSequenceTrigger.h` | [API](limen-cinematics-api-a-limen-level-sequence-trigger.md) |
 `FLimenLevelSequenceTriggered` | Dynamic multicast delegate | `Actors/LimenLevelSequenceTrigger.h` | [API](limen-cinematics-api-f-limen-level-sequence-triggered.md) |
 `ULimenDynamicLevelSequenceComponent` | Actor component | `Components/LimenDynamicLevelSequenceComponent.h` | [API](limen-cinematics-api-u-limen-dynamic-level-sequence-component.md) |
 `FLimenCinematicsModule` | Module interface | `LimenCinematics.h` | [API](limen-cinematics-api-f-limen-cinematics-module.md) |

## Consuming the Module

Declare `LimenCinematics` and the modules whose types your code uses directly. The following list covers all three systems.

```csharp
PublicDependencyModuleNames.AddRange(new string[]
{
    "Core", "CoreUObject", "Engine",
    "LevelSequence", "MovieScene",
    "LimenCore", "LimenSaveSystem", "LimenCinematics"
});
```

The private dependency on `LimenWidgets` does not affect consumers. Its only visible use in the module is an include of `Widgets/LimenBaseHudWidget.h` in `LimenCinematicActor.cpp`, and no type from that header is referenced.

## Automation Tests

`Private/Tests/LimenCinematicRuntimeTests.cpp` is compiled when `WITH_DEV_AUTOMATION_TESTS` is set. Each test builds a minimal game world.

 Test | Covers |
 :--- | :--- |
 `Limen.Core.Cinematics.InputRestorationAndCancellation` | Input and view restoration after stop, cancel, delayed blends, actor destruction, and a negative exit blend time. |
 `Limen.Core.Cinematics.TriggerMissingAssetAndLifecycle` | Missing sequence, disabled trigger, world teardown, single use, re-enable, cleanup, and saved state loaded before `BeginPlay`. |
 `Limen.Core.Cinematics.DynamicMissingAssetPendingStopAndTeardown` | Detached component, missing or wrong-type asset, stop before the queued play, deactivation, and `EndPlay`. |

Run them from the editor's automation window by filtering on `Limen.Core.Cinematics`.
