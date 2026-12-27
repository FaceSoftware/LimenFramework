# ALimenAtomicSpawnManager

 | |
 :--- | :--- |
 **Module** | `LimenManagedSpawns` |
 **Header** | `#include "Managers/LimenAtomicSpawnManager.h"` |
 **Inherits** | `ALimenGameplayManager` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenAtomicSpawnManager` coordinates one-shot spawning across active `ULimenAtomicSpawner` components in its world. Each `FAtomicSpawnParameters` entry specifies an actor class, a tag, a total, and optional per-spawner limits; the manager finds matching volumes, randomizes processing order, distributes attempts across them, and returns actors that were actually created. It is an explicit coordinator rather than an automatically running subsystem: callers invoke one of its `SpawnItems()` overloads.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `SpawnParameters` | `TArray<FAtomicSpawnParameters>` | Empty | `UPROPERTY(EditDefaultsOnly, Category="Spawn Parameters")`; protected | Parameter sets used by the no-argument `SpawnItems()` overload. |

## Functions

### `ALimenAtomicSpawnManager`
```cpp
ALimenAtomicSpawnManager();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Performs no additional initialization; spawn configuration comes from `SpawnParameters` or the explicit call argument.

### `SpawnItems` (parameterized)
```cpp
TArray<AActor*> SpawnItems(const TArray<FAtomicSpawnParameters>& ItemParameters);
```
* **Specifiers:** C++ only
* **Parameters:**
  * `ItemParameters` — Per-item request configurations. Each entry is processed in a randomized order; its `SpawnTag` selects candidate spawner components.
* **Returns:** All valid actors successfully spawned during this call. It can return fewer actors than requested when the request cannot be satisfied at runtime or individual spawn calls fail.
* **Behavior:** In editor builds it first validates every request and logs an error, returning an empty array before spawning anything if a request fails feasibility checks. It then shuffles the requests and, for each positive total, gathers active, tag-compatible spawners and shuffles them. In rounds, it chooses a randomized amount for each spawner from `MinAmountPerSpawner` through `MaxAmountPerSpawner` when the maximum toggle is enabled; with the toggle disabled, the upper bound is `MinAmountPerSpawner + 1`. It clamps assignments to the remaining total and counts only successfully spawned actors. The final assignment may therefore be less than the configured minimum. Processing stops when the total is reached or a complete round yields no successful spawn. A zero total is accepted by feasibility checks and results in no spawning; negative totals are infeasible. Non-editor builds skip infeasible entries rather than aborting the entire call.

### `SpawnItems` (configured)
```cpp
TArray<AActor*> SpawnItems();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The actors successfully created while processing the configured parameter array.
* **Behavior:** Delegates to `SpawnItems(SpawnParameters)`.

## Lifecycle & Usage Notes

The manager searches its current world when `SpawnItems()` is called. Candidate components must be valid, active, and tag-compatible; their owning actors must not be pending destruction. A positive-total request needs a valid actor class, at least one matching spawner, a positive minimum amount, and—when the maximum toggle is enabled—a maximum no smaller than the minimum. The editor preflight also rejects a request when `ceil(TotalAmount / matching-spawner-count)` exceeds an enabled maximum; it does not preflight whether the configured minimum can be met across spawners. The manager relies on the global random-stream utilities for shuffling and randomized per-spawner amounts. Parameterized calls process copies of the input entries, so their internal `SpawnedAmount` counters are not persisted to the caller. The manager does not expose delegates, retain spawned actors, replicate results, or run automatically.

```cpp
TArray<AActor*> Spawned = SpawnManager->SpawnItems();
```

## Related
* [Atomic Spawning System](limen-managed-spawns-system-atomic-spawning.md)
* [Quick Start: Atomic Spawning](limen-managed-spawns-quickstart-atomic-spawning.md)
* [FAtomicSpawnParameters API](limen-managed-spawns-api-fatomic-spawn-parameters.md)
* [ULimenAtomicSpawner API](limen-managed-spawns-api-ulimen-atomic-spawner.md)
* [Module Overview](limen-managed-spawns-overview.md)