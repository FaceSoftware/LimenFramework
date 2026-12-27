# Objective Lifecycle

| | |
| :--- | :--- |
| **Module** | `LimenObjectives` |
| **Entry Point** | `ALimenObjectivesManager` (actor in a level) |
| **Dependencies** | `Core`, `CoreUObject`, `Engine`, `LimenCore` (`ALimenGameplayManager`, logging), `LimenSaveSystem` (`ILimenSaveObjectInterface`) |

## Overview & Problem Solved

A game needs one authority for each goal: what it is called, how far it has advanced, whether it has started or finished, which player it belongs to, and what should be saved. This system models each goal as an actor class (`ALimenObjective`) and creates the instances through one manager (`ALimenObjectivesManager`). Gameplay code asks the manager for an objective by class and needs no level reference to it.

Use it for named goals with their own logic. An objective stores one pair of progress numbers, but your subclass decides what they mean and when the goal is complete. The module does not replicate, so it is not a shared-quest solution for multiplayer.

Listing the started objectives for a pawn and showing them in UI is the job of [Objective Tracking](limen-objectives-system-objective-tracking.md).

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ALimenObjective`](limen-objectives-api-alimen-objective.md) | `Abstract`, `Blueprintable` base actor for one objective. Derives from [`ALimenGameplayManager`](limen-core-api-limen-gameplay-manager.md) and implements `ILimenSaveObjectInterface`. |
| [`FObjectiveData`](limen-objectives-api-f-objective-data.md) | Blueprint struct with the objective's identity, text, state, and progress. |
| [`EObjectiveState`](limen-objectives-api-e-objective-state.md) | `NotStarted`, `InProgress`, `Completed`, `Impossible`. |
| [`ALimenObjectivesManager`](limen-objectives-api-alimen-objectives-manager.md) | Spawns one instance of each configured objective class and answers queries. Also a gameplay manager. |
| `FObjectiveDataDelegate` | `(ALimenObjective* Objective, const FObjectiveData& NewData)`, the type of all objective delegates. |
| [`ULimenObjectiveDataAsset`](limen-objectives-api-ulimen-objective-data-asset.md) | Data asset with `UniqueName`, `Title`, and `Description`. No class in the module reads it. |

### `FObjectiveData`

Every member is marked `SaveGame`.

| Member | Type | Default | Blueprint access | Meaning |
| :--- | :--- | :--- | :--- | :--- |
| `UniqueName` | `FName` | `None` | None | Stable identity. |
| `Title` | `FText` | Empty | Read/write | Display title. |
| `Description` | `FText` | Empty | Read/write | Display description. |
| `State` | `EObjectiveState` | `NotStarted` | Read/write | Lifecycle state. |
| `CurrentProgress` | `float` | `0` | Read/write | Progress value, set through `SetObjectiveProgress`. |
| `MaxProgress` | `float` | `0` | Read/write | Target value. The module never compares it with `CurrentProgress`. |

The struct declares its own `operator=`, which copies all six members and returns `void`, so assignments cannot be chained. Blueprint can edit a copy of the struct, but cannot write it back to the objective.

### `ALimenObjective`

Authored defaults are protected and `EditDefaultsOnly`. Set them in a subclass constructor or in Blueprint class defaults.

| Member | Constructor default |
| :--- | :--- |
| `UniqueName` | `DefaultObjectiveName` |
| `Title` | `DefaultObjectiveTitle` |
| `Description` | `DefaultObjectiveDescription` |

The runtime members are private: `ObjectiveData` (`SaveGame`), `BoundPlayerController`, and `BoundPawn` (neither is saved).

| Function | Access | Behavior |
| :--- | :--- | :--- |
| `BindToPlayer(PlayerController, Pawn)` | Public, `BlueprintCallable`, `BlueprintAuthorityOnly` | Starts the objective. See [Starting](#starting). |
| `BindToCurrentPlayer()` | Public, C++ only | Calls `BindToPlayer` with the world's first player controller and its pawn. Asserts if there is no controller. |
| `SetObjectiveProgress(Current, Max)` | Protected, `BlueprintCallable` | Changes the progress values. See [Progress](#progress). |
| `CompleteObjective()` | Protected, `BlueprintCallable` | Completes the objective once. |
| `LoadObjectiveForPlayer(PlayerController, Pawn, NewData)` | Public, C++ only | Overwrites the bindings and data without validation, then broadcasts `OnObjectiveLoaded`. |
| `ResetObjective()` | Public, C++ only | Restores the authored identity and text, clears state, progress, and bindings, then broadcasts `OnObjectiveReset`. |
| `GetObjectiveData()`, `GetData()` | Public, `BlueprintCallable` | Identical. Both return the runtime data by `const` reference. |
| `IsCompleted()` | Public, `BlueprintCallable` | `State == Completed`. |
| `GetBoundPlayerController()`, `GetBoundPawn()` | Public, `BlueprintCallable` | The bound objects, or `nullptr`. |

| Delegate | When it fires |
| :--- | :--- |
| `OnObjectiveAdded` | A `BindToPlayer` call succeeds. |
| `OnObjectiveUpdated` | A `SetObjectiveProgress` call changes a value. |
| `OnObjectiveCompleted` | The first `CompleteObjective` call. |
| `OnObjectiveLoaded` | Every `LoadObjectiveForPlayer` call. |
| `OnObjectiveReset` | Every `ResetObjective` call. |

All five are public, `BlueprintAssignable`, and `BlueprintCallable`.

#### Save interface

| Method | Behavior |
| :--- | :--- |
| `ShouldSaveData()`, `ShouldLoadData()` | Return `true`. |
| `PreDataSaved()`, `PostDataSaved()`, `PreDataLoaded()`, `PostDataLoaded()` | Empty. |
| `GetUniqueDeterministicId()` | Returns the authored `UniqueName` member, not `ObjectiveData.UniqueName`. |

### `ALimenObjectivesManager`

| Member | Description |
| :--- | :--- |
| `ObjectivesClassList` | Private, `EditDefaultsOnly`, Category `Limen\|Setup`. The objective classes to create. Because it is private, fill it in the class defaults of a Blueprint subclass. |
| `ObjectiveInstances` | Private. The initialized objectives, in list order. |
| `OnInitialized` | Public native multicast delegate, `(ALimenObjectivesManager*)`. Broadcast at the end of `Start()`. |

All query functions are C++ only.

| Function | Behavior |
| :--- | :--- |
| `FindObjective<ObjectiveClass>()` | Meant to return the first instance that **is a** `ObjectiveClass`. Does not compile for subclasses, see [Limitations](#limitations-edge-cases). |
| `FindObjective(const TSubclassOf<ALimenObjective>&)` | First instance whose class is **exactly** the argument, or `nullptr`. Asserts on a null class. |
| `GetObjectivesInstances()` | All instances. |
| `GetObjectivesForPlayer(Controller, Pawn)` | Instances whose bound controller **and** bound pawn equal the arguments. Passing two null pointers returns the unbound objectives. |
| `LoadObjectivesForPlayer(Controller, Pawn, Classes)` | Puts the matching instances into the pawn's objective component and returns them. |

<!-- BUG: ALimenObjectivesManager::FindObjective<ObjectiveClass>() returns ALimenObjective* as ObjectiveClass* without a cast, so it fails to compile when instantiated with a subclass -->

`LoadObjectivesForPlayer` asserts if the controller or pawn is null, if a class has no exact instance, or if the pawn has no `ULimenObjectiveComponent`. It calls [`ULimenObjectiveComponent::LoadObjectives`](limen-objectives-system-objective-tracking.md#bulk-loading), which replaces the component's list. It does **not** bind the objectives to the player, change their state, or restore any data.

## Lifecycle & Data Flow

### Initialization

Both classes are gameplay managers. `ALimenGameplayManager` in `LimenCore` calls their `Start()` while the actor is being initialized, without waiting for `BeginPlay`. See [Gameplay Framework](limen-core-system-gameplay-framework.md).

<!-- TODO: verify in LimenCore the exact hook that calls ALimenGameplayManager::Start() and the conditions under which it is refused; the module only shows that a spawned objective is initialized before BeginPlay -->

1. `ALimenObjectivesManager::Start()` calls `Super::Start()` and empties `ObjectiveInstances`.
2. For each class in `ObjectivesClassList` it spawns the objective deferred, with itself as owner, at the identity transform. If the spawn returns `nullptr`, it logs a warning and continues with the next class.
3. It subscribes to the objective's `OnObjectiveAdded`.
4. It finishes spawning. During this step the objective initializes, and its `Start()` copies `UniqueName`, `Title`, and `Description` into `ObjectiveData`.
5. It stores the instance only if the actor is still valid and `HasInitialized()` returns `true`. Otherwise it logs a warning. The manager does not destroy a rejected actor itself.
6. After the last class, it broadcasts `OnInitialized`.

`OnInitialized` fires from inside `Start()` and is not replayed. A listener must subscribe before the manager initializes, which for a spawned manager means using a deferred spawn. Code that runs at `BeginPlay` or later can query a level-placed manager directly.

### Starting {id="starting"}

`BindToPlayer` returns without any notification if the controller is null or the state is not `NotStarted`. Otherwise it:

1. Stores the controller and pawn.
2. Sets the state to `InProgress`.
3. Broadcasts `OnObjectiveAdded`.
4. Calls the `ObjectiveStarted` hook.

The broadcast comes first so that listeners can subscribe before the hook runs. A hook that completes the objective immediately is therefore safe: the objective is added and tracked first, then completed.

The manager receives `OnObjectiveAdded` and calls `TrackObjective` on the bound pawn's `ULimenObjectiveComponent`:

| Bound pawn | Result |
| :--- | :--- |
| Has the component | The objective is tracked. |
| Has no component | Nothing happens and nothing is logged. |
| Null | The manager logs a warning. The objective is `InProgress` but untracked. |

A pawnless start is valid. `BindToPlayer` ignores later calls, so to attach a pawn afterwards, call `LoadObjectiveForPlayer(Controller, Pawn, Objective->GetData())` and then `TrackObjective(Objective)`.

### Progress {id="progress"}

`SetObjectiveProgress(NewCurrentProgress, NewMaxProgress)`:

1. Returns if the objective is completed.
2. Clamps each value to at least `0`. The current value is not clamped to the maximum.
3. Returns if both values equal the stored ones.
4. Stores the values.
5. Calls the `ObjectiveDataChanged` hook.
6. Broadcasts `OnObjectiveUpdated`.

Reaching `MaxProgress` does not complete the objective. The function does not require the `InProgress` state, so an objective that has not started can also accumulate progress, and starting it does not clear that progress.

If `ObjectiveDataChanged` calls `CompleteObjective`, `OnObjectiveCompleted` fires **before** `OnObjectiveUpdated`. Call `SetObjectiveProgress` first and `CompleteObjective` after it returns to keep the usual order.

### Completion

`CompleteObjective` returns if the objective is already completed. Otherwise it sets `Completed`, calls the `ObjectiveCompleted` hook with the bound controller and pawn (either can be null), and broadcasts `OnObjectiveCompleted`. It does not require the objective to be `InProgress` and does not change the progress values.

### State summary

| From | Call | To |
| :--- | :--- | :--- |
| `NotStarted` | `BindToPlayer` | `InProgress` |
| Any state except `Completed` | `CompleteObjective` | `Completed` |
| Any | `ResetObjective` | `NotStarted` |
| Any | `LoadObjectiveForPlayer` | The state in the supplied data |

No code in the module sets `Impossible`.

### Saving and loading

The module does not save anything by itself. It marks `ObjectiveData` as `SaveGame` and implements the save interface. Your save code must capture the objective actors and restore them, matched by `GetUniqueDeterministicId()`. See [Object Serialization](limen-save-system-system-object-serialization.md).

Restoring the `SaveGame` property is not enough:

* The controller and pawn bindings are not saved.
* `OnObjectiveLoaded` does not fire, because only `LoadObjectiveForPlayer` broadcasts it.
* No component tracks the objective.
* `BindToPlayer` ignores the call if the state is no longer `NotStarted`.

To reconnect a restored objective, call `LoadObjectiveForPlayer(Controller, Pawn, Objective->GetData())` and then `TrackObjective(Objective)` on the pawn's component. The same steps apply to a respawned pawn.

### Teardown

Neither class overrides `EndPlay`. The manager does not destroy the objectives when it is destroyed. The objectives are ordinary actors and are removed with their world.

## Decoupling & Extension Points

* **Objective subclasses** are the main extension point. Override these `BlueprintNativeEvent` hooks (all are empty by default):

  | Hook | Called |
  | :--- | :--- |
  | `ObjectiveStarted(PlayerController, Pawn)` | By `BindToPlayer`, after `OnObjectiveAdded`. |
  | `ObjectiveDataChanged(NewData)` | By `SetObjectiveProgress`, before `OnObjectiveUpdated`. |
  | `ObjectiveCompleted(PlayerController, Pawn)` | By `CompleteObjective`, before `OnObjectiveCompleted`. |

* **Progress and completion** are protected. A subclass must call `SetObjectiveProgress` and `CompleteObjective` from its own logic, or expose public functions that do.
* **Data assets.** To author text in a `ULimenObjectiveDataAsset`, add a property for it to your subclass and copy its values into `UniqueName`, `Title`, and `Description` in a `Start()` override, **before** calling `Super::Start()`.
* **`Start()` override.** Always call `Super::Start()`. The objective's implementation is what fills the runtime identity and text.
* **Manager.** `Start()` is the only behavior it overrides. The query functions are not `virtual`.

## Limitations & Edge Cases {id="limitations-edge-cases"}

* **Template query does not compile.** `FindObjective<ObjectiveClass>()` returns a base pointer as a derived pointer without a cast. Use `Cast<ObjectiveClass>(Manager->FindObjective(ObjectiveClass::StaticClass()))`, or loop over `GetObjectivesInstances()` and `Cast` each entry if subclasses must match.
* **One instance per class.** The gameplay manager base class is designed around a single instance of a class. A second actor of a managed objective class is expected to be rejected, so list each class once and do not also place it in the level. Take care when one listed class derives from another.
  <!-- TODO: verify in LimenCore how ALimenGameplayManager treats duplicate and derived classes -->
* **Unique names.** The default `UniqueName` is the same for every subclass. Give each objective its own value, or save records collide.
* **Saved text wins.** `Title` and `Description` are saved, so restoring an old save brings back the text stored in it.
* **Do not destroy managed objectives.** The manager's queries dereference every stored entry without a null or validity check.
* **Reset does not untrack.** `ResetObjective` leaves the objective in any component that tracks it. Binding it again to the same pawn logs a duplicate warning, and binding it to another pawn leaves both components listening.
* **Authority.** Only `BindToPlayer` is marked `BlueprintAuthorityOnly`, which affects Blueprint calls. C++ calls are not checked.
* **No replication.** The module does not replicate objective data or bindings.
* **One player.** An objective stores one controller and one pawn.

## Related

* [Quick Start: Objective Lifecycle](limen-objectives-quickstart-objective-lifecycle.md)
* [Objective Tracking](limen-objectives-system-objective-tracking.md)
* [Module Overview](limen-objectives-overview.md)
