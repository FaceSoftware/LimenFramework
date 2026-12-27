# LimenManagedSpawns

| |
:--- | :--- |
**Plugin** | `LimenCore` (Limen Core 1.0, beta, engine association 5.3) |
**Module** | `LimenManagedSpawns` |
**Type** | `Runtime` |
**Loading Phase** | `Default` |

## Overview

`LimenManagedSpawns` spawns actors at runtime according to rules you configure. It contains two independent systems:

* **Atomic Spawning** performs a one-shot, synchronous distribution of a fixed number of actors across box volumes placed in the world. Volumes are selected by component tag, and each request can cap how many actors one volume receives.
* **Dynamic Spawning** is a timer-driven actor component that spawns one actor at a time until a cap is reached. Subclasses decide when and where to spawn. The ranged variant, which picks navigation mesh points around a center, is deprecated in favor of an Environment Query (EQS) in your own subclass.

The two systems share the module but no code. Neither one calls the other.

Both are C++ driven. The module declares no `UFUNCTION`, delegate, subsystem, Gameplay Tag, or Project Settings class, and nothing in it starts spawning by itself. The module contains no replication code or authority checks.

The module class, `FLimenManagedSpawnsModule`, has empty `StartupModule()` and `ShutdownModule()` implementations.

## Dependencies

From `LimenManagedSpawns.Build.cs`:

Visibility | Modules |
:--- | :--- |
Public | `Core`, `LimenCore` |
Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `NavigationSystem`, `LimenCore`, `LimenGlobalRandomStream` |

* `LimenCore` is listed in both arrays. The public entry is the one that matters.
* `Slate` and `SlateCore` are listed, but none of the module's source files include anything from them.
* The public headers derive from `CoreUObject` and `Engine` types (`UActorComponent`, `UBoxComponent`), while both modules are listed as private. Add `CoreUObject` and `Engine` to your own `.Build.cs` and do not rely on receiving them through this module.

## Systems

System | Purpose | Guides |
:--- | :--- | :--- |
Atomic Spawning | Distributes item sets across tag-matched spawner volumes in a single call. | [Architecture](limen-managed-spawns-system-atomic-spawning.md), [Quick Start](limen-managed-spawns-quickstart-atomic-spawning.md) |
Dynamic Spawning | Spawns actors repeatedly on a timer, with overridable timing and placement. | [Architecture](limen-managed-spawns-system-dynamic-spawning.md), [Quick Start](limen-managed-spawns-quickstart-dynamic-spawning.md) |

## Public Types

Type | Header | System |
:--- | :--- | :--- |
[`FLimenManagedSpawnsModule`](limen-managed-spawns-api-flimen-managed-spawns-module.md) | `LimenManagedSpawns.h` | Module entry point |
[`ULimenAtomicSpawner`](limen-managed-spawns-api-ulimen-atomic-spawner.md) | `Components/LimenAtomicSpawner.h` | Atomic Spawning |
[`ALimenAtomicSpawnerActor`](limen-managed-spawns-api-alimen-atomic-spawner-actor.md) | `Components/LimenAtomicSpawner.h` | Atomic Spawning |
[`FAtomicSpawnParameters`](limen-managed-spawns-api-fatomic-spawn-parameters.md) | `Managers/LimenAtomicSpawnManager.h` | Atomic Spawning |
[`ALimenAtomicSpawnManager`](limen-managed-spawns-api-alimen-atomic-spawn-manager.md) | `Managers/LimenAtomicSpawnManager.h` | Atomic Spawning |
[`ULimenDynamicSpawnerComponent`](limen-managed-spawns-api-ulimen-dynamic-spawner-component.md) | `Components/LimenDynamicSpawnerComponent.h` | Dynamic Spawning |
[`ULimenRangedDynamicSpawner`](limen-managed-spawns-api-ulimen-ranged-dynamic-spawner.md) | `Components/LimenDynamicSpawnerComponent.h` | Dynamic Spawning (deprecated) |

## Known Issues

Read the linked system page before relying on the affected behavior.

Issue | System |
:--- | :--- |
The dynamic spawner asserts when `SpawnActor` returns null, which a `GetSpawnParameters()` override can cause. | [Dynamic Spawning](limen-managed-spawns-system-dynamic-spawning.md) |
The base `GetSpawnTransform()` returns the world origin, not the component origin its header comment describes. | [Dynamic Spawning](limen-managed-spawns-system-dynamic-spawning.md) |

## Automation Tests

`Private/Tests/LimenAtomicSpawnTests.cpp` is compiled when `WITH_DEV_AUTOMATION_TESTS` is set. It covers Atomic Spawning only; the module has no tests for Dynamic Spawning.

Test | Covers |
:--- | :--- |
`Limen.ManagedSpawns.BatchesAndTags` | Tag selection, inactive spawners, per-spawner caps, and exact totals over several rounds. |
`Limen.ManagedSpawns.EmptyRequests` | Empty requests, zero amounts, null classes, and inactive spawners. |
`Limen.ManagedSpawns.FailedSpawnWithFloorSnap` | A spawner without a world, and failed actor spawns. |
`LimenPerformance.Core.ManagedSpawns.ActorScaling` | Spawn time for several spawner and actor counts (performance filter). |
