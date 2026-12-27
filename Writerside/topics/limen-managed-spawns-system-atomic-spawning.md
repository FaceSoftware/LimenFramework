# Atomic Spawning

| |
:--- | :--- |
**Module** | `LimenManagedSpawns` |
**Entry Point** | `ALimenAtomicSpawnManager` (distributed requests) or `ULimenAtomicSpawner` (one volume) |
**Dependencies** | `LimenCore`, `LimenGlobalRandomStream`, `Engine`, `CoreUObject` |

## Overview & Problem Solved

Atomic Spawning answers the question "place this many of these actors somewhere among these areas". You mark the areas with box components, describe each item type in an `FAtomicSpawnParameters` entry, and call the manager once. It chooses the volumes, splits the total between them, and returns the spawned actors.

The work is synchronous: every actor exists when `SpawnItems` returns. It suits level population such as loot, pickups, or props. To spawn actors gradually over time, use [Dynamic Spawning](limen-managed-spawns-system-dynamic-spawning.md).

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`ULimenAtomicSpawner`](limen-managed-spawns-api-ulimen-atomic-spawner.md) | A `UBoxComponent` that spawns actors at random points in its bounds, records them, and optionally snaps them to the floor. |
[`ALimenAtomicSpawnerActor`](limen-managed-spawns-api-alimen-atomic-spawner-actor.md) | An `ALimenGameplayActor` whose root is an `ULimenAtomicSpawner`, for placing a volume directly in a level. |
[`FAtomicSpawnParameters`](limen-managed-spawns-api-fatomic-spawn-parameters.md) | One request entry: class, tag, total, per-spawner limits, and floor snapping. |
[`ALimenAtomicSpawnManager`](limen-managed-spawns-api-alimen-atomic-spawn-manager.md) | An `ALimenGameplayManager` that finds matching volumes and distributes each entry between them. |

The manager and the volumes hold no references to each other. The manager searches the world for `ULimenAtomicSpawner` components on every request, so a volume takes part as soon as it exists, is active, and has a matching tag.

`ALimenGameplayActor` and `ALimenGameplayManager` come from the `LimenCore` module.

### Request entry

Property | Type | Default | Meaning |
:--- | :--- | :--- | :--- |
`ActorClass` | `TSubclassOf<AActor>` | `AActor` | Class to spawn. |
`SpawnTag` | `FName` | `None` | Selects volumes by component tag. |
`TotalAmount` | `int32` | `1` | Number of actors wanted across all matching volumes. |
`bUseMaxAmountPerSpawner` | `bool` | `true` | Enables the per-volume cap. |
`MaxAmountPerSpawner` | `int32` | `1` | Most actors one volume may receive from this entry in one call. |
`MinAmountPerSpawner` | `int32` | `1` | Smallest batch size the manager draws for a volume. Must be greater than `0`. |
`bSnapToFloor` | `bool` | `false` | Drops each spawned actor onto the surface below it. |

All properties are `EditAnywhere` in the `Limen` category. The struct is not `BlueprintType`. `bUseMaxAmountPerSpawner` is an inline edit-condition toggle for `MaxAmountPerSpawner`. The struct also holds a private `SpawnedAmount` counter that only the manager reads and writes.

The editor clamps `TotalAmount`, `MaxAmountPerSpawner`, and `MinAmountPerSpawner` to `0` or more. A `MinAmountPerSpawner` of `0` can therefore be entered, but it makes the entry invalid unless `TotalAmount` is also `0`.

<warning>

`MinAmountPerSpawner` is **not** a guarantee that every volume receives that many actors. The last batch is reduced to the remaining total, the cap can reduce a later batch below the minimum, and volumes visited after the total is reached receive nothing.

</warning>

### Tag matching

`IsTagCompatible` compares the requested name with the **component** tags of the volume. Actor tags and Gameplay Tags are not involved.

Volume component tags | Requested `SpawnTag` | Match |
:--- | :--- | :--- |
None | `None` | Yes |
None | `Loot` | No |
`Loot` | `Loot` | Yes |
`Loot` | `None` | No |
`Loot`, `Ammo` | `Ammo` | Yes |

## Lifecycle & Data Flow

### Initialization

* The `ULimenAtomicSpawner` constructor disables ticking and collision, sets all collision responses to ignore, and enables auto activation.
* `ALimenAtomicSpawnerActor` creates the component, makes it the root, and disables actor ticking.
* `ALimenAtomicSpawnManager` does nothing at construction or `BeginPlay`. Your code must call `SpawnItems`.

### Distributing a request

`SpawnItems()` with no arguments forwards the `SpawnParameters` array to `SpawnItems(ItemParameters)`. `SpawnParameters` is `EditDefaultsOnly`, so set it in the class defaults of a Blueprint subclass or in a C++ subclass, not on a placed instance.

1. **Editor validation** (`WITH_EDITOR` builds only). Every entry is checked. If any entry fails, an error `Unable to spawn all items of class: <ClassName>` is logged through `ULimenCoreStatics::LimenLog` and the call returns an empty array without spawning anything.
2. **Entry order.** The entries are shuffled with `ULimenGlobalRandomStreamUtils::ShuffleArray`. The manager updates its counter on the shuffled copy, so `SpawnParameters` and your own array are not modified and can be reused.
3. **Volume search.** For each entry, every actor in the world is iterated and its `ULimenAtomicSpawner` components are collected if they are active and tag compatible.
4. **Entry validation.** The entry is skipped if it fails the check below or `TotalAmount` is not positive.
5. **Rounds.** The volumes are shuffled and visited in turn. Volumes without a valid owner, or whose owner is being destroyed, are skipped. For each volume the manager draws a batch size, limits it to the volume's remaining cap, and calls `SpawnItem`.
6. **Termination.** Rounds repeat until the total is reached, or until a full round spawns nothing.

An entry is valid when its `TotalAmount` is `0`, or when all of the following hold:

* `TotalAmount` is positive.
* `ActorClass` is set.
* At least one volume matches.
* `MinAmountPerSpawner` is greater than `0`.
* With the cap enabled, `MaxAmountPerSpawner >= MinAmountPerSpawner`.
* With the cap enabled, `ceil(TotalAmount / volume count) <= MaxAmountPerSpawner`.

The batch size is a random integer from the global random stream, between `MinAmountPerSpawner` and `MaxAmountPerSpawner`, or between `MinAmountPerSpawner` and `MinAmountPerSpawner + 1` when the cap is disabled. It never exceeds the remaining total.

<!-- TODO: verify that ULimenGlobalRandomStreamSubsystem::RandomIntRange includes both bounds; its source is outside this module -->

The cap is tracked per entry and per call. Two entries that use the same tag each get the full cap, and a second call starts again from zero.

<warning>

Editor and packaged builds treat an invalid entry differently. In the editor, one invalid entry cancels the whole call and logs an error. In non-editor builds, only that entry is skipped, silently, and the others still spawn.

</warning>

### Spawning in one volume

`SpawnItem(Class, Amount, bSnapToFloor)` returns an empty array if the component is inactive, the class is invalid, there is no world, `Amount` is not positive, or the global random stream subsystem is unavailable. Otherwise, for each actor:

1. A point is drawn from the world-space, axis-aligned box that encloses the component.
2. The actor is spawned at that point with zero rotation.
3. A successful actor is added to the result and to the internal `SpawnedActors` list, then optionally snapped.

Every spawn uses the component's `SpawnParams`: no instigator, no owner, and `AdjustIfPossibleButAlwaysSpawn` collision handling. This overrides the **Spawn Collision Handling Method** of the spawned class, so an encroaching actor is moved if possible and spawned either way.

Failed spawns, for example of an abstract class, are left out, so the result can be shorter than `Amount`.

`GetSpawnedItemsCount()` returns the size of `SpawnedActors`. The list is never pruned, so the value is the number of actors this component has ever spawned, including destroyed ones.

### Floor snapping

`SnapToFloor` traces from the actor location **1000 units** straight down on the `ECC_Camera` channel, using complex collision and ignoring only the actor itself. On a hit, the actor is teleported to the hit point raised by half the height of its colliding bounds (including child actors), plus a very small margin.

### Teardown

The system registers no timers or delegates. Destroying a volume or manager does not destroy the actors it spawned.

## Decoupling & Extension Points

* **Component tags** route item types to volumes without any reference between the manager and the level.
* **Any actor** can host a volume, because `ULimenAtomicSpawner` is a `BlueprintSpawnableComponent`. An actor can hold several.
* **Activation** turns a volume on and off: call `Deactivate()` to exclude it and `Activate()` to restore it.
* **Manager subclassing** is the way to fill `SpawnParameters` and choose when to call `SpawnItems`.
* **Volume actor subclassing:** `ALimenAtomicSpawnerActor` is exported, and its protected `AtomicSpawnerComponent` is available to subclasses.

The module provides no virtual hooks, interfaces, or delegates for this system. `SpawnItem`, `IsTagCompatible`, and the distribution helpers are not virtual.

## Limitations & Edge Cases

* **Rotated volumes:** points come from the axis-aligned box around the component, so a rotated volume can spawn actors outside its visible box.
* **Search cost:** each entry iterates every actor in the world. Editor builds do this twice per entry because of the validation pass.
* **Partial results:** a valid entry can still produce fewer actors than requested if spawns fail. The manager logs no message for this.
* **Shared volumes:** capacity is checked and capped per entry. Entries with the same tag do not share a budget, so one volume can receive the cap from each of them.
* **Uneven distribution:** batches are random and the loop stops at the total. Some matching volumes can receive nothing.
* **Seeding:** positions come from the global random stream. A repeatable layout also depends on the same volumes being found in the same order.
* **Snap surface:** surfaces that ignore the `Camera` channel are passed through. Previously spawned actors that block it can be treated as the floor.
* **Snap offset:** the offset assumes the actor pivot is at the center of its colliding bounds. An actor with a pivot at its base ends up floating, and one without colliding components is placed with its pivot at the hit point.
* **Snap distance:** if nothing is hit within 1000 units, the actor stays at its spawn point.
* **Networking:** call these functions on the server when the spawned classes replicate.
* **Blueprint:** `SpawnItems` and `SpawnItem` are not exposed to Blueprint.

## Related

* [Quick Start: Atomic Spawning](limen-managed-spawns-quickstart-atomic-spawning.md)
* [Module Overview](limen-managed-spawns-overview.md)
