# ULimenDynamicSpawnerComponent

 | |
 :--- | :--- |
 **Module** | `LimenManagedSpawns` |
 **Header** | `#include "Components/LimenDynamicSpawnerComponent.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`ULimenDynamicSpawnerComponent` is an abstract timer-driven actor spawner. Once a caller starts its timer, each callback checks its configured actor class and asks virtual hooks whether to spawn and which transform and spawn parameters to use. Derived classes customize those decisions; the base implementation uses an identity transform and permits spawning. The component tracks spawned actors through weak references and can destroy those that remain valid.

The component is independent of the one-shot `ALimenAtomicSpawnManager` workflow. It does not start itself on `BeginPlay`, and none of its methods are exposed as `UFUNCTION`s in this header.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ClassToSpawn` | `TSubclassOf<AActor>` | Unset | `UPROPERTY(EditDefaultsOnly, Category="Limen")`; protected | Actor class passed to the world spawn call on each successful timer attempt. The callback checks this value and asserts if it is null. |
 `SpawnInterval` | `float` | `1` second | `UPROPERTY(EditDefaultsOnly, Category="Limen")`; protected | Repeating timer interval in seconds. The constructor does not validate or clamp it. |
 `MaxSpawns` | `int32` | `20` | `UPROPERTY(EditDefaultsOnly, Category="Limen", meta=(ClampMin="1"))`; protected | Maximum number of spawn results recorded by the component. When the recorded count reaches this value, the callback stops the timer and returns before another spawn. |
 `MaxSpawnRetries` | `int32` | `0` | `UPROPERTY(EditDefaultsOnly, Category="Limen", meta=(ClampMin="-1"))`; protected | Additional transform attempts within one timer callback after the first fails. Zero permits one attempt per callback; a positive value `N` permits up to `N + 1` attempts in that callback. Negative values permit one attempt per callback, allowing later timer callbacks to retry. |
 `SpawnedActors` | `TArray<TWeakObjectPtr<AActor>>` | Empty | `UPROPERTY()`; protected | Weak references recorded for successful spawn results. Destroyed actors remain as invalid entries in the array. |
 `SpawnTimerHandle` | `FTimerHandle` | Default constructed | Private C++ member | Identifies this component's repeating timer in the world's timer manager. |

## Functions

### `ULimenDynamicSpawnerComponent`
```cpp
ULimenDynamicSpawnerComponent();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets `SpawnInterval` to `1`, `MaxSpawnRetries` to `0`, and `MaxSpawns` to `20`. The actor class remains unset until configured.

### `StartTimer`
```cpp
void StartTimer();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Asserts if this component's timer is already active, then registers `Wrapper_TrySpawn` as a repeating callback using `SpawnInterval`. It directly accesses `GetWorld()` and assumes a valid world and timer manager.

### `StopTimer`
```cpp
void StopTimer();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Asserts if the timer is inactive; otherwise clears it through the world's timer manager.

### `IsTimerActive`
```cpp
bool IsTimerActive() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Whether the world's timer manager reports this timer active.
* **Behavior:** Queries the timer handle through `GetWorld()`; it does not handle a missing world.

### `IsActorSet`
```cpp
bool IsActorSet() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `true` when `ClassToSpawn` is non-null.
* **Behavior:** Checks only whether a spawn class is configured; it does not validate that the class can be spawned in the current world.

### `DespawnAllActors`
```cpp
void DespawnAllActors();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Iterates the weak references returned by `GetSpawnedActors()` and calls `Destroy()` on each reference that is still valid. It does not clear the stored array or stop the timer.

### `GetSpawnedActors`
```cpp
TArray<TWeakObjectPtr<AActor>> GetSpawnedActors();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A copy of the array of weak references recorded for spawned actors.
* **Behavior:** Returns the stored array by value; it does not filter expired or invalid references.

### `ShouldSpawn`
```cpp
virtual bool ShouldSpawn();
```
* **Specifiers:** C++ virtual hook; protected
* **Parameters:** None.
* **Returns:** `true` in the base implementation.
* **Behavior:** The timer callback checks this hook once before requesting a transform. Derived overrides can skip the current timer callback by returning `false`; they do not cause the callback to loop.

### `GetSpawnTransform`
```cpp
virtual bool GetSpawnTransform(FTransform& OutTransform);
```
* **Specifiers:** C++ virtual hook; protected
* **Parameters:**
  * `OutTransform` — Output transform used by the actor spawn call.
* **Returns:** `true` in the base implementation.
* **Behavior:** Sets `OutTransform` to `FTransform::Identity` and returns true. Identity is the world origin with no rotation and unit scale; the base implementation does not use the component's location.

### `GetSpawnParameters`
```cpp
virtual FActorSpawnParameters GetSpawnParameters();
```
* **Specifiers:** C++ virtual hook; protected
* **Parameters:** None.
* **Returns:** Spawn parameters whose collision handling override is `AlwaysSpawn`.
* **Behavior:** Provides the parameters passed to `UWorld::SpawnActor`; subclasses can override this policy.

### `Wrapper_TrySpawn`
```cpp
void Wrapper_TrySpawn();
```
* **Specifiers:** C++ only; private timer callback
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Asserts that `ClassToSpawn` is set. If the recorded array length is at least `MaxSpawns`, it stops the timer and returns. It then returns immediately when `ShouldSpawn()` is false. Otherwise it calls `GetSpawnTransform()` up to `MaxSpawnRetries + 1` times when that value is nonnegative, or once when it is negative. If no transform is produced it returns without spawning. On success it obtains spawn parameters, calls `SpawnActor` through the current world, asserts that the result is non-null, and records the returned actor as a weak reference.

## Lifecycle & Usage Notes

The component requires a valid world for timer operations and spawning. Call `StartTimer()` only after it has a world and a valid `ClassToSpawn`; calling it twice or stopping an inactive timer triggers `checkf`. The default `MaxSpawnRetries` value of zero permits one transform attempt on each timer callback. A `-1` value likewise permits one attempt per callback, so a failed transform is retried on a later timer tick. When a positive retry count is configured, additional attempts happen within the same callback. A false result from `ShouldSpawn()` skips that callback's spawn attempt; it does not loop. The base `GetSpawnTransform()` returns identity, which places actors at the world origin rather than the component location.

The stored weak references are not pruned, so `MaxSpawns` compares against the number of entries recorded rather than the number of currently valid actors. Despawning destroys valid actors but does not stop future timer callbacks.

<!-- BUG: The base GetSpawnTransform() returns FTransform::Identity (world origin), despite its header comment describing the component origin. -->
<!-- BUG: Wrapper_TrySpawn asserts when SpawnActor returns null instead of handling a failed spawn gracefully. -->

## Related
* [Dynamic Spawning System](limen-managed-spawns-system-dynamic-spawning.md)
* [Quick Start: Dynamic Spawning](limen-managed-spawns-quickstart-dynamic-spawning.md)
* [ULimenRangedDynamicSpawner API](limen-managed-spawns-api-ulimen-ranged-dynamic-spawner.md)
* [Module Overview](limen-managed-spawns-overview.md)