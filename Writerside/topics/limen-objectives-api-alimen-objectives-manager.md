# ALimenObjectivesManager

| | |
| :--- | :--- |
| **Module** | `LimenObjectives` |
| **Header** | `#include "Managers/LimenObjectivesManager.h"` |
| **Inherits** | `ALimenGameplayManager` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenObjectivesManager` owns the configured objective actor classes and creates their runtime instances when its `Start()` override runs. It can find those instances, select instances for a player, and connect selected instances to a pawn's `ULimenObjectiveComponent`. Its ownership model is one manager-created instance per configured class entry; it does not clone an objective per player or itself bind selected objectives to the supplied player.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnInitialized` | `FObjectivesManagerInit` | No listeners | Native multicast delegate; not a `UPROPERTY` | Broadcast after `Start()` has finished spawning and storing all configured objective instances. Carries this manager. |
| `ObjectivesClassList` | `TArray<TSubclassOf<ALimenObjective>>` | Empty unless configured | `EditDefaultsOnly, Category="Limen\|Setup"` (private) | Authored classes spawned by `Start()`, in array order. |
| `ObjectiveInstances` | `TArray<ALimenObjective*>` | Empty | `UPROPERTY()` (private) | Runtime actor instances created from `ObjectivesClassList`; exposed read-only by `GetObjectivesInstances()`. |

## Functions

### `ALimenObjectivesManager`
```cpp
ALimenObjectivesManager();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Has an empty body; it does not configure defaults.

### `Start`
```cpp
virtual void Start() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls `Super::Start()`, empties the instance array while retaining capacity, then deferred-spawns each configured objective class with the manager as owner. A failed spawn is logged and skipped. For a spawned actor it binds `OnObjectiveAdded`, finishes spawning, and stores the instance only if it remains valid and reports `HasInitialized()`; otherwise it logs a warning. Finally it broadcasts `OnInitialized`.

### `LoadObjectivesForPlayer`
```cpp
TArray<ALimenObjective*> LoadObjectivesForPlayer(
    APlayerController* Controller,
    APawn* Pawn,
    const TArray<TSubclassOf<ALimenObjective>>& InObjectives) const;
```
* **Specifiers:** C++ only
* **Parameters:**
  * `Controller` — Must be non-null; checked with `check`.
  * `Pawn` — Must be non-null; checked with `check` and searched for an objective component.
  * `InObjectives` — Objective classes to locate among this manager's already spawned instances.
* **Returns:** The corresponding objective instance pointers in input order.
* **Behavior:** For each class, calls the exact-class `FindObjective` overload and asserts that a matching instance exists. It then asserts that the pawn has a `ULimenObjectiveComponent`, passes the resolved array to `LoadObjectives`, and returns it. This method does not call `LoadObjectiveForPlayer` or assign the supplied controller/pawn to the objective actors.

### `GetObjectivesForPlayer`
```cpp
TArray<ALimenObjective*> GetObjectivesForPlayer(
    const APlayerController* Controller,
    const APawn* Pawn) const;
```
* **Specifiers:** C++ only
* **Parameters:** `Controller` and `Pawn` — Values compared against each objective's bound references; null values are not rejected.
* **Returns:** A new array containing instances whose bound controller and pawn both compare equal to the supplied pointers.
* **Behavior:** Iterates all manager instances and includes only exact pointer matches for both arguments.

### `GetObjectivesInstances`
```cpp
const TArray<ALimenObjective*>& GetObjectivesInstances() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A const reference to the manager's runtime instance array.
* **Behavior:** Exposes the stored instances without copying the array.

### `FindObjective<ObjectiveClass>`
```cpp
template<typename ObjectiveClass>
ObjectiveClass* FindObjective() const;
```
* **Specifiers:** C++ template; `static_assert` requires `ObjectiveClass` to derive from `ALimenObjective`.
* **Parameters:** None.
* **Returns:** Intended to return the first stored actor for which `IsA<ObjectiveClass>()` is true, or `nullptr` if none matches. As written, it returns an `ALimenObjective*` where `ObjectiveClass*` is required; this compiles when `ObjectiveClass` is `ALimenObjective`, but not when it is a derived objective class.
* **Behavior:** Iterates `ObjectiveInstances` in order, tests each actor with `IsA<ObjectiveClass>()`, and returns the first matching base pointer. The implicit base-to-derived pointer conversion makes calls instantiated with a subclass fail to compile.

### `FindObjective`
```cpp
ALimenObjective* FindObjective(const TSubclassOf<ALimenObjective>& ObjectiveClass) const;
```
* **Specifiers:** C++ only
* **Parameters:** `ObjectiveClass` — Must be non-null; checked with `check`.
* **Returns:** First instance whose concrete `GetClass()` exactly equals the requested class, or `nullptr` when no exact match is found.
* **Behavior:** Performs an exact class comparison over the stored instance array; it does not use subclass matching.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnInitialized` | `FObjectivesManagerInit(ALimenObjectivesManager* ObjectivesManager)` | Once at the end of each `Start()` call, after the configured spawn loop. |

## Lifecycle & Usage Notes

Call queries only after `Start()` has populated `ObjectiveInstances`. The manager binds its `ObjectiveAdded` handler before finishing each spawned actor; when that event fires, the handler returns for a null actor, logs a warning and returns when the bound pawn is null, then tracks the objective if that pawn has a `ULimenObjectiveComponent`. If no component exists it does nothing. `LoadObjectivesForPlayer` requires both a valid controller and pawn, and the pawn component; it replaces the component's list but does not bind the objective instances to that player.

<!-- BUG: FindObjective<ObjectiveClass>() returns ALimenObjective* without casting it to ObjectiveClass*, so instantiating the template with an ALimenObjective subclass fails to compile. -->

## Related
* [Objective Lifecycle](limen-objectives-system-objective-lifecycle.md)
* [Quick Start: Objective Lifecycle](limen-objectives-quickstart-objective-lifecycle.md)
* [Module Overview](limen-objectives-overview.md)
* [`ALimenObjective` API Reference](limen-objectives-api-alimen-objective.md)
* [`ULimenObjectiveComponent` API Reference](limen-objectives-api-ulimen-objective-component.md)