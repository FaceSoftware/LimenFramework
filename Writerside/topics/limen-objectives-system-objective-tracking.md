# Objective Tracking

| | |
| :--- | :--- |
| **Module** | `LimenObjectives` |
| **Entry Point** | `ULimenObjectiveComponent` (on the player pawn) |
| **Dependencies** | `Core`, `CoreUObject`, `Engine`, `LimenCore` (logging), `LimenWidgets` (`ULimenGameMenuWidget`), `UMG` |

## Overview & Problem Solved

UI and gameplay code usually care about "the objectives of this player", not about each objective actor. `ULimenObjectiveComponent` keeps that list on the pawn and forwards the events of the objectives in it, so a listener subscribes once. `ULimenObjectiveInventory` is the base widget that receives the component.

The component does not create, start, advance, complete, or save objectives. Those belong to [Objective Lifecycle](limen-objectives-system-objective-lifecycle.md).

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ULimenObjectiveComponent`](limen-objectives-api-ulimen-objective-component.md) | `BlueprintSpawnableComponent` that holds references to tracked objectives and rebroadcasts their events. It does not tick. |
| [`ULimenObjectiveInventory`](limen-objectives-api-ulimen-objective-inventory.md) | `Abstract`, `Blueprintable` subclass of `ULimenGameMenuWidget` that stores a component and notifies Blueprint. |
| [`ALimenObjective`](limen-objectives-api-alimen-objective.md) | The tracked actor. |
| [`ALimenObjectivesManager`](limen-objectives-api-alimen-objectives-manager.md) | Calls `TrackObjective` automatically when one of its objectives starts. |

### `ULimenObjectiveComponent`

The list itself, `ObjectivesList`, is a private `UPROPERTY`.

| Function | Access | Behavior |
| :--- | :--- | :--- |
| `bool TrackObjective(ALimenObjective*)` | Public, C++ only | Adds the objective and subscribes to it. Returns `false` and logs a warning for a duplicate. Asserts on null. |
| `bool IsTrackingObjective(ALimenObjective*) const` | Public, C++ only | Whether the instance is in the list. |
| `void LoadObjectives(const TArray<ALimenObjective*>&)` | Public, C++ only | Replaces the list, subscribes to the new entries, and broadcasts `OnObjectivesLoaded`. |
| `GetObjectives() const` | Public, `BlueprintCallable` | The list, in insertion order, including completed objectives. |
| `void UntrackObjective(ALimenObjective*)` | Protected | Removes one entry, unsubscribes, and broadcasts `OnObjectivesUntracked`. |
| `void ResetObjectives()` | Protected | Empties the list, then unsubscribes from and reports each entry. |

| Delegate (all `BlueprintAssignable`) | Parameter | When it fires |
| :--- | :--- | :--- |
| `OnNewObjectiveAdded` | `ALimenObjective*` | A successful `TrackObjective`. |
| `OnObjectiveUpdated` | `ALimenObjective*` | A tracked objective broadcasts `OnObjectiveUpdated`, normally because its progress changed. |
| `OnObjectiveCompleted` | `ALimenObjective*` | A tracked objective is completed. |
| `OnObjectivesLoaded` | `ULimenObjectiveComponent*` | At the end of `LoadObjectives`. |
| `OnObjectivesUntracked` | `ALimenObjective*` | Once for each valid objective removed by `UntrackObjective`, `ResetObjectives`, or `LoadObjectives`. |

### `ULimenObjectiveInventory`

| Function | Access | Behavior |
| :--- | :--- | :--- |
| `BindObjectiveComponent(Component)` | Public, `BlueprintCallable` | Stores the component and calls `OnObjectiveComponentBound`. Accepts null. |
| `GetBoundObjectiveComponent() const` | Protected, `BlueprintCallable` | The stored component, or `nullptr`. |
| `OnObjectiveComponentBound(Component)` | Protected, `BlueprintImplementableEvent` | Implement in a Widget Blueprint to build the view. |

The widget does not subscribe to any component delegate and draws nothing itself. Your Widget Blueprint does both.

## Lifecycle & Data Flow

### Initialization

The component needs no setup. It overrides neither `BeginPlay` nor `EndPlay`, and it starts with an empty list. The widget does not look for a component: your code passes it in.

### Tracking

1. Gameplay code calls `ALimenObjective::BindToPlayer`.
2. The objective broadcasts `OnObjectiveAdded` to the manager.
3. The manager finds the component on the bound pawn and calls `TrackObjective`.
4. The component adds the objective and subscribes to its `OnObjectiveUpdated` and `OnObjectiveCompleted`.
5. It broadcasts `OnNewObjectiveAdded` and logs `Added new objective`.
6. The objective then runs its `ObjectiveStarted` hook, so progress or completion reported there is already forwarded.

Call `TrackObjective` yourself for an objective that the manager did not create, that was started without a pawn, or that was already started (for example after loading or respawning). `TrackObjective` does not check the objective's state or bindings, and it does not replay past events.

### Updates and completion

`SetObjectiveProgress` → objective `OnObjectiveUpdated` → component `OnObjectiveUpdated`.

`CompleteObjective` → objective `OnObjectiveCompleted` → component `OnObjectiveCompleted`. The objective stays in the list. Read its `IsCompleted()` to show it differently.

The component does not subscribe to `OnObjectiveLoaded` or `OnObjectiveReset`. Loading or resetting a tracked objective raises no component event.

### Bulk loading {id="bulk-loading"}

`LoadObjectives`, also reached through `ALimenObjectivesManager::LoadObjectivesForPlayer`, does this:

1. Copies the supplied array, so passing the component's own list is safe.
2. Runs `ResetObjectives`. Every previously tracked objective is reported through `OnObjectivesUntracked`, even if it is about to be added again.
3. Adds each non-null entry once and subscribes to it.
4. Broadcasts `OnObjectivesLoaded`.

It does not broadcast `OnNewObjectiveAdded`. A UI must handle `OnObjectivesLoaded` to show loaded objectives.

### Removal

`UntrackObjective` ignores a null pointer and does nothing for an objective that is not tracked. Otherwise it removes the entry, removes both subscriptions, and broadcasts `OnObjectivesUntracked`.

`ResetObjectives` moves the list out before notifying, so listeners already see an empty list. Entries that are no longer valid are dropped without a notification.

Removal only affects the component. The objective keeps its state, progress, and player bindings.

### Teardown

The component is destroyed with its pawn. It does not broadcast `OnObjectivesUntracked`, and the objectives are not changed: their state stays the same and they are not rebound to another pawn.

## Decoupling & Extension Points

* **Delegates** are the intended integration point. The component knows nothing about widgets.
* **Widget Blueprint.** Implement `OnObjectiveComponentBound` to read `GetObjectives()` and subscribe to the delegates. Changing the view needs no C++.
* **Component subclass.** `UntrackObjective` and `ResetObjectives` are protected, so a subclass can expose them. No function is `virtual`, and the event handlers are private.
* **Without the manager.** `TrackObjective` accepts any `ALimenObjective`.

## Limitations & Edge Cases

* **No public removal.** From outside the class, only `LoadObjectives`, which replaces the whole list, removes entries. Passing an empty array clears it.
* **C++ only changes.** `TrackObjective` and `LoadObjectives` are not Blueprint callable.
* **New pawn, empty list.** A respawned or newly possessed pawn has its own component. Nothing transfers entries. See [reconnecting objectives](limen-objectives-system-objective-lifecycle.md#starting).
* **Added after start.** The component learns of an objective only when `TrackObjective` or `LoadObjectives` is called. A component added to a pawn later is not filled retroactively.
* **No replication.** The component does not replicate its list. Clients do not receive it.
* **Events carry no data.** Component delegates pass the objective only. Read `GetData()` for its values.
* **Not saved.** The list is not marked `SaveGame`.

## Related

* [Quick Start: Objective Tracking](limen-objectives-quickstart-objective-tracking.md)
* [Objective Lifecycle](limen-objectives-system-objective-lifecycle.md)
* [Module Overview](limen-objectives-overview.md)
