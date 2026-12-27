# FAtomicSpawnParameters

 | |
 :--- | :--- |
 **Module** | `LimenManagedSpawns` |
 **Header** | `#include "Managers/LimenAtomicSpawnManager.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FAtomicSpawnParameters` describes one actor class and its distribution requirements for an `ALimenAtomicSpawnManager::SpawnItems()` call. It selects compatible spawners by component tag and provides the requested total, per-spawner limits, and optional floor snapping. The manager consumes these values; the struct does not spawn actors itself.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ActorClass` | `TSubclassOf<AActor>` | `AActor::StaticClass()` | `UPROPERTY(EditAnywhere, Category="Limen")` | Class requested for each spawned actor. The manager rejects a nonzero request if this is unset. |
 `SpawnTag` | `FName` | `NAME_None` (default-constructed `FName`) | `UPROPERTY(EditAnywhere, Category="Limen")` | Compared exactly with candidate spawners' component tags; an untagged spawner matches a `None` request. |
 `TotalAmount` | `int32` | `1` | `UPROPERTY(EditAnywhere, Category="Limen", meta=(ClampMin="0"))` | Total number of successful actors requested across matching spawners. A zero total requires no matching spawner; a negative total is rejected by the manager. |
 `bUseMaxAmountPerSpawner` | `bool` | `true` | `UPROPERTY(EditAnywhere, Category="Limen", meta=(InlineEditConditionToggle))` | Enables the maximum amount per individual spawner. |
 `MaxAmountPerSpawner` | `int32` | `1` | `UPROPERTY(EditAnywhere, Category="Limen", meta=(ClampMin="0", EditCondition=bUseMaxAmountPerSpawner))` | Upper bound on how many actors one spawner may contribute for this parameter set. |
 `MinAmountPerSpawner` | `int32` | `1` | `UPROPERTY(EditAnywhere, Category="Limen", meta=(ClampMin="0"))` | Lower bound used when the manager randomizes the amount assigned to a spawner. For positive totals, the manager requires this value to be greater than zero. |
 `bSnapToFloor` | `bool` | `false` | `UPROPERTY(EditAnywhere, Category="Limen")` | Requests each matching spawner to snap successful actors to a blocking surface below the spawn point. |
 `SpawnedAmount` | `int32` | `0` | Private C++ member; accessible to `ALimenAtomicSpawnManager` through friendship | Internal running count used while the manager distributes this parameter set. It is not a reflected/editable property. |

## Functions

### `FAtomicSpawnParameters`
```cpp
FAtomicSpawnParameters();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets the actor class to `AActor::StaticClass()`, the total, minimum, and maximum amounts to `1`, the internal spawned count to `0`, enables the per-spawner maximum, and disables floor snapping. The default `SpawnTag` is `None`.

## Lifecycle & Usage Notes

Create or configure this struct and pass it to the manager's parameterized `SpawnItems()` overload, or set it in the manager's `SpawnParameters` property for the no-argument overload. The manager randomizes each per-spawner amount starting at `MinAmountPerSpawner`, clamps the final assignment to the remaining total, and applies `MaxAmountPerSpawner` only when `bUseMaxAmountPerSpawner` is true. When that toggle is false, the manager still chooses a random amount from the minimum through minimum plus one. Zero total is treated as an empty request; a positive total requires a valid actor class and at least one active tag-compatible spawner.

## Related
* [Atomic Spawning System](limen-managed-spawns-system-atomic-spawning.md)
* [Quick Start: Atomic Spawning](limen-managed-spawns-quickstart-atomic-spawning.md)
* [ALimenAtomicSpawnManager API](limen-managed-spawns-api-alimen-atomic-spawn-manager.md)