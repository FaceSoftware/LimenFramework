# Dynamic Spawning

| |
:--- | :--- |
**Module** | `LimenManagedSpawns` |
**Entry Point** | Your `ULimenDynamicSpawnerComponent` subclass |
**Dependencies** | `Engine`, `CoreUObject`, `NavigationSystem` (deprecated ranged variant) |

## Overview & Problem Solved

Dynamic Spawning produces actors over time, for example a stream of enemies around a point. A component on an owner actor runs a looping timer, spawns at most one actor per firing, and stops itself at a cap. Virtual functions decide when and where each actor appears.

To place a fixed number of actors in level volumes at once, use [Atomic Spawning](limen-managed-spawns-system-atomic-spawning.md).

<warning>

`ULimenRangedDynamicSpawner` is marked `UE_DEPRECATED(5.5, ...)`. For new code, subclass `ULimenDynamicSpawnerComponent` and pick spawn locations with an Environment Query (EQS) in `GetSpawnTransform`. The module does not include an EQS-based implementation.

</warning>

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`ULimenDynamicSpawnerComponent`](limen-managed-spawns-api-ulimen-dynamic-spawner-component.md) | Abstract `UActorComponent` that owns the timer, the cap, the list of spawned actors, and the policy hooks. |
[`ULimenRangedDynamicSpawner`](limen-managed-spawns-api-ulimen-ranged-dynamic-spawner.md) | **Deprecated.** Concrete subclass that picks a random reachable navigation point around a center and faces the actor toward it. |

### Configuration

Property | Type | Default | Meaning |
:--- | :--- | :--- | :--- |
`ClassToSpawn` | `TSubclassOf<AActor>` | Unset | Class spawned by the timer. |
`SpawnInterval` | `float` | `1` | Seconds between attempts. |
`MaxSpawns` | `int32` | `20` | Cap on actors recorded by the component (`ClampMin="1"`). |
`MaxSpawnRetries` | `int32` | `0` | Extra transform attempts within one firing after the first fails (`ClampMin="-1"`). |
`MinSpawnRange` | `float` | `0` | Ranged variant only. Reserved for subclasses; not read by the module. |
`MaxSpawnRange` | `float` | `0` | Ranged variant only. Search radius around the center. |

All are protected, `EditDefaultsOnly`, in the `Limen` category.

### Public functions

Function | Behavior |
:--- | :--- |
`StartTimer()` | Starts the looping timer. Asserts if it is already active. |
`StopTimer()` | Clears the timer. Asserts if it is not active. |
`IsTimerActive()` | Returns whether the timer is active. |
`IsActorSet()` | Returns whether `ClassToSpawn` is set. |
`DespawnAllActors()` | Destroys every recorded actor that is still valid. |
`GetSpawnedActors()` | Returns a copy of the recorded weak pointers, including stale ones. |

None of them is exposed to Blueprint. The timer functions require a valid world.

### Policy hooks

Hook | Base behavior | Ranged behavior |
:--- | :--- | :--- |
`ShouldSpawn()` | Returns `true`. | Unchanged. |
`GetSpawnTransform(OutTransform)` | Writes `FTransform::Identity`, which is the **world origin**, and returns `true`. | Picks a reachable navigation point; returns `false` if none is found. |
`GetSpawnParameters()` | Uses `ESpawnActorCollisionHandlingMethod::AlwaysSpawn`. | Unchanged. |
`GetSpawnCenter()` | Not declared. | Returns `FVector::ZeroVector`. Ranged variant only. |

<!-- BUG: ULimenDynamicSpawnerComponent::GetSpawnTransform returns FTransform::Identity (world origin) although the header comment says component origin -->

The header describes the base transform as the component origin, but a `UActorComponent` has no transform and the implementation returns the world origin. Override `GetSpawnTransform` in any real subclass.

## Lifecycle & Data Flow

### Initialization

The constructors only set default values. The component does not override `BeginPlay`, so your code must call `StartTimer()`. The first attempt happens one `SpawnInterval` later. An interval of `0` or less does not produce a running timer.

### Each timer firing

The private `Wrapper_TrySpawn` callback runs these steps:

1. Assert that `ClassToSpawn` is set.
2. If `SpawnedActors.Num() >= MaxSpawns`, call `StopTimer()` and return.
3. If `ShouldSpawn()` returns `false`, return. The timer keeps running and asks again at the next firing.
4. Call `GetSpawnTransform` until it returns `true` or the attempts run out. If every attempt fails, return.
5. Call `GetSpawnParameters()` and spawn the actor.
6. Assert that the actor exists, then record a weak pointer to it.

### Retries

`MaxSpawnRetries` | Attempts per firing |
:--- | :--- |
`-1` | 1 |
`0` (default) | 1 |
`N > 0` | `N + 1` |

All attempts run back to back on the game thread, so they only help when `GetSpawnTransform` can give a different result on each call. A firing that fails every attempt is not fatal: the looping timer tries again after `SpawnInterval`. In the current implementation, `-1` and `0` therefore behave the same.

### The spawn cap

At most `MaxSpawns` actors are recorded. The timer stops on the firing **after** the last successful spawn, so `IsTimerActive()` stays `true` for one more interval. Calling `StartTimer()` again while the cap is full spawns nothing and stops the timer at its first firing.

The cap counts every actor ever recorded. Destroying an actor, including through `DespawnAllActors()`, does not remove its entry, so it does not free a slot. Only a subclass can clear the protected `SpawnedActors` array.

<!-- BUG: Wrapper_TrySpawn asserts with check() when SpawnActor returns null, for example when a GetSpawnParameters override uses a collision handling method that can refuse the spawn -->

<warning>

A null result from `SpawnActor` is treated as a programming error, not as a failed attempt. If you override `GetSpawnParameters()`, keep a collision handling method that always spawns (`AlwaysSpawn` or `AdjustIfPossibleButAlwaysSpawn`).

</warning>

### Ranged placement (deprecated)

`ULimenRangedDynamicSpawner::GetSpawnTransform`:

1. Gets the world's `UNavigationSystemV1` with `CastChecked`, which asserts if there is none.
2. Calls `GetSpawnCenter()`.
3. Requests a random reachable point within `MaxSpawnRange` of the center. Returns `false` if the query fails.
4. Sets the location to that point, the rotation to look from the point at the center, and the scale to `1`.

The random point comes from the navigation system. The global random stream used by Atomic Spawning is not involved, so seeding that stream does not reproduce these positions.

### Teardown

The component does not override `EndPlay`. It neither clears its timer explicitly nor destroys its spawned actors. Call `StopTimer()` (after checking `IsTimerActive()`) and `DespawnAllActors()` yourself if you need either. `SpawnedActors` holds weak pointers, so the component does not keep spawned actors alive.

## Decoupling & Extension Points

* Override `GetSpawnTransform()` to choose locations, for example with an Environment Query.
* Override `ShouldSpawn()` to pause or throttle spawning, for example with a limit on living actors.
* Override `GetSpawnParameters()` to set the owner, instigator, or collision handling.
* In existing `ULimenRangedDynamicSpawner` subclasses, override `GetSpawnCenter()` to follow the owner or another target.

The system has no delegates, so there is no notification when an actor spawns or the cap is reached. Poll `GetSpawnedActors()` and `IsTimerActive()`.

## Limitations & Edge Cases

* **Failed spawn:** if `SpawnActor` returns null, for example for an abstract class, the `check` asserts.
* **Null world:** the timer functions dereference `GetWorld()` without checking it.
* **Missing class:** a running timer with no `ClassToSpawn` asserts. Check `IsActorSet()` before starting.
* **Assertions:** `check` and `checkf` are normally compiled out of shipping builds, so the invalid calls above are not caught there.
* **Ranged height:** the location is a point on the navigation mesh with no height offset. With `AlwaysSpawn`, a character can start partly inside the floor.
* **Ranged pitch:** the look-at rotation includes pitch when the center and the chosen point differ in height.
* **Ranged minimum:** `MinSpawnRange` has no effect, so actors can appear at the center.
* **Component menu:** neither class has `BlueprintSpawnableComponent`. Add the component in C++, or expose your own subclass with that metadata.
* **Blueprint:** the functions and hooks are C++ only.
* **No tests:** the module's automation tests do not cover this system.
* **Networking:** start the timer on the server when the spawned class replicates.

## Related

* [Quick Start: Dynamic Spawning](limen-managed-spawns-quickstart-dynamic-spawning.md)
* [Module Overview](limen-managed-spawns-overview.md)
