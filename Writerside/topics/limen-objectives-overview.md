# LimenObjectives

| | |
| :--- | :--- |
| **Plugin** | `LimenCore` |
| **Module** | `LimenObjectives` |
| **Type** | `Runtime` |
| **Loading Phase** | `Default` |
| **Public Dependencies** | `Core`, `CoreUObject`, `Engine`, `LimenCore`, `LimenSaveSystem`, `LimenWidgets`, `UMG` |
| **Private Dependencies** | `Slate`, `SlateCore` |

## Overview

`LimenObjectives` provides quest-style objectives. Each objective is an actor class that holds its own title, description, state, and progress. A manager placed in the level creates one instance of each configured objective, and a component on the player pawn lists the objectives that have been started for it. A base menu widget connects that component to UI.

The module does not decide when an objective starts, advances, or finishes. Your gameplay code binds an objective to a player, and your objective subclass reports progress and completes itself.

The module sets up no replication. The design fits single-player games: the manager creates one instance of each objective class, and an instance stores one player controller and one pawn.

## Systems

| System | Covers | Architecture | Quick Start |
| :--- | :--- | :--- | :--- |
| Objective Lifecycle | `ALimenObjective`, `FObjectiveData`, `EObjectiveState`, `ALimenObjectivesManager`, `ULimenObjectiveDataAsset` | [System](limen-objectives-system-objective-lifecycle.md) | [Quick Start](limen-objectives-quickstart-objective-lifecycle.md) |
| Objective Tracking | `ULimenObjectiveComponent`, `ULimenObjectiveInventory` | [System](limen-objectives-system-objective-tracking.md) | [Quick Start](limen-objectives-quickstart-objective-tracking.md) |

## API Reference

| Type | Reference |
| :--- | :--- |
| `ALimenObjective` | [API Reference](limen-objectives-api-alimen-objective.md) |
| `ALimenObjectivesManager` | [API Reference](limen-objectives-api-alimen-objectives-manager.md) |
| `EObjectiveState` | [API Reference](limen-objectives-api-e-objective-state.md) |
| `FObjectiveData` | [API Reference](limen-objectives-api-f-objective-data.md) |
| `FLimenObjectivesModule` | [API Reference](limen-objectives-api-flimen-objectives-module.md) |
| `ULimenObjectiveComponent` | [API Reference](limen-objectives-api-ulimen-objective-component.md) |
| `ULimenObjectiveDataAsset` | [API Reference](limen-objectives-api-ulimen-objective-data-asset.md) |
| `ULimenObjectiveInventory` | [API Reference](limen-objectives-api-ulimen-objective-inventory.md) |

## Using the Module

Add the module to your `.Build.cs`:

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "LimenObjectives" });
```

The modules whose types appear in the public headers (`LimenCore`, `LimenSaveSystem`, `LimenWidgets`, `UMG`, and the engine core modules) are public dependencies of `LimenObjectives`. List the ones your own code uses directly as well.

The `FLimenObjectivesModule` startup and shutdown functions are empty. The module has no settings to configure.

## Logging

The module defines the `LogLimenObjectives` log category in `LogMacros/LimenObjectivesLogMacros.h`. It is not declared with `LIMENOBJECTIVES_API`, so do not log to it from another module.

| Message | Verbosity | Cause |
| :--- | :--- | :--- |
| `Failed to spawn objective of class ...` | Warning | A manager list entry could not be spawned. |
| `Objective of class ... failed to initialize` | Warning | A spawned objective was destroyed or did not initialize. |
| `Objective ... was bound without a pawn and is not tracked` | Warning | A managed objective was started with a null pawn. |
| `Attempted to add a duplicate objective` | Warning | `TrackObjective` was called for an already tracked instance. |
| `Added new objective` | Log | `TrackObjective` succeeded. |

## Automation Tests

The tests are in `Private/Tests` and are compiled when `WITH_DEV_AUTOMATION_TESTS` is set.

| Test | Verifies |
| :--- | :--- |
| `Limen.Objectives.Lifecycle` | Null controller, pawnless start, repeated binding, and single completion. |
| `Limen.Objectives.ResetAndReload` | Authored identity and text, restoring data, reset, and restart. |
| `Limen.Objectives.Progress` | Progress notifications, clamping, no-op changes, and no changes after completion. |
| `Limen.Objectives.LoadThenComplete` | `LoadObjectives` filtering, reloading the tracked list, and event forwarding. |
| `Limen.Objectives.UntrackThenComplete` | Untrack notifications and removal of event forwarding. |
| `Limen.Objectives.CompleteOnStart` | An objective that completes in its start hook is added first and forwards completion. |

The tests cover `ALimenObjective` and `ULimenObjectiveComponent`. The manager and the widget have no tests in this module.

## Known Issues

Read these before building on the module:

* `ALimenObjectivesManager::FindObjective<ObjectiveClass>()` does not compile for a subclass of `ALimenObjective`. Use the `TSubclassOf` overload and `Cast`.
* `ULimenObjectiveComponent` does not react to `ResetObjective` or `LoadObjectiveForPlayer`. A reset objective stays in the list.
* Player bindings and component lists are not saved. You must reconnect restored objectives.

Details are on the two system pages.

<!-- BUG: ALimenObjectivesManager::FindObjective<ObjectiveClass>() returns ALimenObjective* as ObjectiveClass* without a cast, so it fails to compile when instantiated with a subclass -->
