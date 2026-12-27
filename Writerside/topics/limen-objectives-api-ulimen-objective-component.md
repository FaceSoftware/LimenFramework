# ULimenObjectiveComponent

| | |
| :--- | :--- |
| **Module** | `LimenObjectives` |
| **Header** | `#include "Components/LimenObjectiveComponent.h"` |
| **Inherits** | `UActorComponent` |
| **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenObjectiveComponent` stores the objective actor pointers currently tracked for its owning actor and exposes delegates for add, update, completion, load, and untrack notifications. The objectives manager uses it to track an objective after the objective broadcasts `OnObjectiveAdded`. The component disables ticking and does not own objective progression; it only tracks references and relays selected actor events.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnNewObjectiveAdded` | `FObjectiveUpdate` | Unbound | `BlueprintAssignable` | Broadcast when `TrackObjective` successfully appends a previously untracked pointer. |
| `OnObjectiveUpdated` | `FObjectiveUpdate` | Unbound | `BlueprintAssignable` | Broadcast when the component receives a tracked objective's `OnObjectiveUpdated` event. |
| `OnObjectiveCompleted` | `FObjectiveUpdate` | Unbound | `BlueprintAssignable` | Broadcast when the component receives a tracked objective's completion event. |
| `OnObjectivesLoaded` | `FObjectiveComponentUpdate` | Unbound | `BlueprintAssignable` | Broadcast after `LoadObjectives` has replaced the list. Carries this component. |
| `OnObjectivesUntracked` | `FObjectiveUpdate` | Unbound | `BlueprintAssignable` | Broadcast when `UntrackObjective` removes one tracked actor or `ResetObjectives` clears a valid tracked actor. |
| `ObjectivesList` | `TArray<ALimenObjective*>` | Empty | `UPROPERTY()` (private) | Current tracked actor pointers; returned by const reference through `GetObjectives()`. |

## Functions

### `ULimenObjectiveComponent`
```cpp
ULimenObjectiveComponent();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Disables the component's primary tick (`bCanEverTick = false`).

### `TrackObjective`
```cpp
bool TrackObjective(ALimenObjective* NewObjective);
```
* **Specifiers:** C++ only
* **Parameters:** `NewObjective` — Must be non-null; a `check` asserts this.
* **Returns:** `false` if the exact pointer is already in the list; otherwise `true` after it is added.
* **Behavior:** Checks for an existing identical pointer, appends the new pointer, binds unique dynamic handlers to the objective's update and completion delegates, broadcasts `OnNewObjectiveAdded`, and logs. It does not compare objective classes or names for duplicates.

### `IsTrackingObjective`
```cpp
bool IsTrackingObjective(ALimenObjective* Test) const;
```
* **Specifiers:** C++ only
* **Parameters:** `Test` — Pointer to test; no null check is performed.
* **Returns:** Whether `ObjectivesList` contains that exact pointer.
* **Behavior:** Uses array pointer containment.

### `LoadObjectives`
```cpp
void LoadObjectives(const TArray<ALimenObjective*>& InObjectives);
```
* **Specifiers:** C++ only
* **Parameters:** `InObjectives` — Objective pointers to track; null entries are skipped and duplicate pointers are kept only once.
* **Returns:** Nothing.
* **Behavior:** Copies the input first so it can safely alias the current list, then calls `ResetObjectives`, reserves capacity, skips null entries, adds each remaining pointer uniquely, and binds update/completion handlers. It then broadcasts `OnObjectivesLoaded(this)`. It does not broadcast `OnNewObjectiveAdded` for loaded entries.

### `GetObjectives`
```cpp
const TArray<ALimenObjective*>& GetObjectives() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Objective Component")`
* **Parameters:** None.
* **Returns:** A const reference to the tracked actor array.
* **Behavior:** Returns the internal list without copying it.

### `UntrackObjective`
```cpp
void UntrackObjective(ALimenObjective* NewObjective);
```
* **Specifiers:** C++ only (protected)
* **Parameters:** `NewObjective` — Pointer to remove; null is ignored.
* **Returns:** Nothing.
* **Behavior:** If the pointer is in the list, removes it, unbinds this component's update and completion handlers from the actor, and broadcasts `OnObjectivesUntracked`. A pointer that is not present has no effect.

### `ResetObjectives`
```cpp
void ResetObjectives();
```
* **Specifiers:** C++ only (protected)
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Moves the current list aside so listeners observe an empty list during notifications. For each still-valid actor it removes this component's update and completion handlers and broadcasts `OnObjectivesUntracked`; it does not reset the actor's own objective data.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnNewObjectiveAdded` | `FObjectiveUpdate(ALimenObjective* Objective)` | After a non-duplicate pointer is stored and event handlers are bound by `TrackObjective`. |
| `OnObjectiveUpdated` | `FObjectiveUpdate(ALimenObjective* Objective)` | When the component's `ObjectiveUpdated` callback receives the tracked actor's update event. |
| `OnObjectiveCompleted` | `FObjectiveUpdate(ALimenObjective* Objective)` | When the component's `ObjectiveCompleted` callback receives the tracked actor's completion event. |
| `OnObjectivesLoaded` | `FObjectiveComponentUpdate(ULimenObjectiveComponent* ObjectiveComponent)` | At the end of `LoadObjectives`, after list replacement. |
| `OnObjectivesUntracked` | `FObjectiveUpdate(ALimenObjective* Objective)` | After explicit untracking or when `ResetObjectives` clears a valid actor. |

## Lifecycle & Usage Notes

The component is non-ticking. Both `TrackObjective` and `LoadObjectives` install dynamic bindings for objective update and completion events. `ResetObjectives` removes the list and those bindings but does not reset objective data. The component does not subscribe to `OnObjectiveReset` or `OnObjectiveLoaded`, so those actor events do not change the tracked list or generate component update notifications.

<!-- BUG: The component does not react to objective reset or load events; an objective reset can remain in the tracked list without a corresponding component notification. -->

## Related
* [Objective Tracking](limen-objectives-system-objective-tracking.md)
* [Quick Start: Objective Tracking](limen-objectives-quickstart-objective-tracking.md)
* [Module Overview](limen-objectives-overview.md)
* [`ALimenObjective` API Reference](limen-objectives-api-alimen-objective.md)
* [`ALimenObjectivesManager` API Reference](limen-objectives-api-alimen-objectives-manager.md)