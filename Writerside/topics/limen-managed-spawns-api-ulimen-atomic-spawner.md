# ULimenAtomicSpawner

 | |
 :--- | :--- |
 **Module** | `LimenManagedSpawns` |
 **Header** | `#include "Components/LimenAtomicSpawner.h"` |
 **Inherits** | `UBoxComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenAtomicSpawner` is a box-shaped spawn volume. It creates a requested number of actors at randomized points within its transformed bounds, exposes its component tags for manager-side selection, and records successful spawns so callers can query the count. It does not decide the total item distribution across volumes; `ALimenAtomicSpawnManager` performs that coordination.

The component can be placed directly on an actor or supplied as the root of `ALimenAtomicSpawnerActor`. It is Blueprint-spawnable as a component, but its spawn and query functions are C++ only.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `SpawnedActors` | `TArray<AActor*>` | Empty | `UPROPERTY()`; private | Strong references to actors successfully returned by this component's spawn calls. The array is used by `GetSpawnedItemsCount()` and is not pruned when an actor is later destroyed. |
 `SpawnParams` | `FActorSpawnParameters` | Default constructed, then `Instigator = nullptr` and `SpawnCollisionHandlingOverride = AdjustIfPossibleButAlwaysSpawn` | Private C++ member | Passed to `UWorld::SpawnActor` for every spawn attempt, applying the configured collision-handling policy. |

## Functions

### `ULimenAtomicSpawner`
```cpp
ULimenAtomicSpawner();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Disables component ticking, enables auto-activation, sets the stored spawn parameters, makes the body ignore all channels, and disables collision.

### `SpawnItem`
```cpp
TArray<AActor*> SpawnItem(const TSubclassOf<AActor>& Class, const int32 Amount, const bool bSnapToFloor);
```
* **Specifiers:** C++ only
* **Parameters:**
  * `Class` — Actor class to instantiate. An invalid class produces an empty result.
  * `Amount` — Number of spawn attempts; values less than or equal to zero produce an empty result.
  * `bSnapToFloor` — If true, each successfully spawned actor is traced downward and moved to the first blocking surface when one is found.
* **Returns:** The actors successfully created during this call; it returns an empty array if the component is inactive, the class or world is invalid, the amount is not positive, or the global random-stream subsystem is unavailable.
* **Behavior:** Gets a global random stream, transforms the component's local bounds into world bounds, and chooses a random point inside the resulting bounding box for each attempt. It calls `SpawnActor` with the class, location, zero rotation, and `SpawnParams`; successful actors are added to both the return array and `SpawnedActors`. If requested, floor snapping uses a complex blocking line trace on `ECC_Camera` extending 1000 units down, ignores the spawned actor, and places its bounds just above the hit location. A trace miss leaves the actor unchanged.

### `IsTagCompatible`
```cpp
bool IsTagCompatible(const FName& Test) const;
```
* **Specifiers:** C++ only
* **Parameters:**
  * `Test` — Tag to compare with this component's `ComponentTags`.
* **Returns:** `true` when `Test` is present in `ComponentTags`; the special case of no component tags and a `None` test also returns `true`.
* **Behavior:** Performs exact `FName` membership matching. It does not use hierarchical Gameplay Tag matching.

### `GetSpawnedItemsCount`
```cpp
int32 GetSpawnedItemsCount() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The number of successful spawns recorded in `SpawnedActors`.
* **Behavior:** Returns the array length, including entries whose actors may have been destroyed since spawning.

## Lifecycle & Usage Notes

The component must be active and have a valid world before it can spawn. Spawn calls use the global random stream and world actor-spawning APIs, so they belong on the game thread. The component is deliberately non-colliding; collision checks are not used to select its spawn point. `SpawnParams` uses `AdjustIfPossibleButAlwaysSpawn`, so spawning is not rejected merely because the requested point overlaps another actor.

```cpp
TArray<AActor*> Spawned = Spawner->SpawnItem(AActor::StaticClass(), 3, false);
```

## Related
* [Atomic Spawning System](limen-managed-spawns-system-atomic-spawning.md)
* [Quick Start: Atomic Spawning](limen-managed-spawns-quickstart-atomic-spawning.md)
* [Module Overview](limen-managed-spawns-overview.md)