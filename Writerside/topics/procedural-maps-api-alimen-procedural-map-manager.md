# ALimenProceduralMapManager

 | |
 :--- | :--- |
 **Module** | `ProceduralMaps` |
 **Header** | `#include "Managers/LimenProceduralMapManager.h"` |
 **Inherits** | `AInfo` |
 **Reflection** | `UCLASS(Blueprintable)` |

## Purpose & Role

`ALimenProceduralMapManager` is the per-instance actor that represents the gameplay-facing lifecycle of a built procedural map. The builder spawns it using the class selected by the map's parameters before starting world-content construction, calls `MapBuilt` after a successful build, and destroys it when that content is successfully destroyed. It does not construct or own the world content itself; project logic calls its notification methods when a player enters or completes the map.

The manager exposes native multicast delegates and query methods so map logic can announce these events and the builder can react. Its default implementation only validates the map pointer passed to `MapBuilt`; it stores no map reference and performs no additional gameplay setup.

## Properties

This class declares no public or protected properties. Its delegate instances and `uint16` notification counters are private implementation state.

## Functions

### `ALimenProceduralMapManager`
```cpp
ALimenProceduralMapManager();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Initializes the completed-map and entered-map notification counts to zero.

### `MapBuilt`
```cpp
virtual void MapBuilt(ULimenProceduralMap* Map);
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** `Map` — the generated data for the map whose world content has just been built; must not be null.
* **Returns:** None.
* **Behavior:** Checks that `Map` is non-null. The base implementation does not retain it or broadcast an event; override this hook if a manager subclass needs to initialize map-specific behavior. It is called by the builder after the build has succeeded.

### `NotifyMapComplete`
```cpp
virtual void NotifyMapComplete();
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Increments the internal completion-notification counter, then broadcasts `OnMapComplete`. There is no built-in once-only guard, so each call broadcasts again.

### `NotifyMapEntered`
```cpp
virtual void NotifyMapEntered();
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Increments the internal entered-map counter, then broadcasts `OnMapEntered`. Each call broadcasts; the manager does not deduplicate players or entries.

### `GetMapCompleteDelegate`
```cpp
FMapComplete& GetMapCompleteDelegate();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** A mutable reference to the manager's native completion multicast delegate.
* **Behavior:** Allows callers to bind or unbind listeners. The delegate is broadcast by `NotifyMapComplete`.

### `GetMapEnteredDelegate`
```cpp
FMapEnter& GetMapEnteredDelegate();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** A mutable reference to the manager's native entered-map multicast delegate.
* **Behavior:** Allows callers to bind or unbind listeners. The delegate is broadcast by `NotifyMapEntered`.

### `GetMapBuilder<T>`
```cpp
template<typename T = ALimenProceduralMapBuilder>
T* GetMapBuilder();
```
* **Specifiers:** C++ only; inline template.
* **Parameters:** `T` — a type derived from `ALimenProceduralMapBuilder`; the compile-time `static_assert` rejects unrelated types.
* **Returns:** The gameplay manager of type `T` found for this actor, or `nullptr` if no matching manager exists or the cast fails.
* **Behavior:** Calls `ALimenGameplayManager::GetGameplayManager(this, T::StaticClass())` and casts the result. The builder reference is resolved at call time rather than saved by the map manager.

### `HasCompletedMap`
```cpp
FORCEINLINE bool HasCompletedMap() const;
```
* **Specifiers:** C++ only; inline.
* **Parameters:** None.
* **Returns:** `true` when the internal completion notification count is greater than zero.
* **Behavior:** Queries notification history; it does not indicate whether the manager is currently active or whether a particular listener handled the event.

### `HasEnteredMap`
```cpp
FORCEINLINE bool HasEnteredMap() const;
```
* **Specifiers:** C++ only; inline.
* **Parameters:** None.
* **Returns:** `true` when the internal entered-map notification count is greater than zero.
* **Behavior:** Queries whether `NotifyMapEntered` has incremented the count at least once.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `FMapComplete` / `OnMapComplete` | `void()` | `NotifyMapComplete` increments its counter and broadcasts. |
| `FMapEnter` / `OnMapEntered` | `void()` | `NotifyMapEntered` increments its counter and broadcasts. |

These are native C++ multicast delegates, not reflected `UPROPERTY` or Blueprint events.

## Lifecycle & Usage Notes

The builder spawns the actor during its map-build transition, subscribes to both delegates after build completion, and destroys the manager after a successful map-content destruction. The builder's listeners use weak references and verify that the same manager is still attached to a built map before forwarding entry/completion notifications to its own virtual hooks. Call the notify functions from game logic associated with the built map; do not assume they are automatically driven by overlap or player state. The private notification counters are `uint16`; after unsigned wraparound, the corresponding `HasCompletedMap` or `HasEnteredMap` query can return false despite prior notifications.

```cpp
if (ALimenProceduralMapManager* Manager = Builder->GetMapManager(MapId))
{
    Manager->NotifyMapEntered();
}
```

## Related
* [Map Manager](procedural-maps-system-map-manager.md)
* [Quick Start: Map Manager](procedural-maps-quickstart-map-manager.md)
* [Map Lifecycle](procedural-maps-system-map-lifecycle.md)
* [Quick Start: Map Lifecycle](procedural-maps-quickstart-map-lifecycle.md)