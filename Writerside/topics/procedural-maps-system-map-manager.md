# Map Manager

 | |
 :--- | :--- |
 **Module** | `ProceduralMaps` |
 **Entry Point** | `ALimenProceduralMapManager` |
 **Dependencies** | `Core`, `CoreUObject`, `Engine`, `GameplayTags`, `LimenCore`, `ProceduralMaps` |

## Overview & Problem Solved

Once a map is built, game code needs to say "a player has entered it" or "it has been completed" without depending on how the map was generated. A map manager is the actor that carries those two events. The builder spawns one for each built map and translates its events into calls that include the map id.

The module does not detect entry or completion. Your own triggers and objectives must call the manager.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenProceduralMapManager`](procedural-maps-api-alimen-procedural-map-manager.md) | `Blueprintable` actor derived from `AInfo`. One per built map. |
 `FMapEnter`, `FMapComplete` | Native multicast delegates with no parameters. |
 `UProceduralMapParameters::GetManagerClass()` | Chooses the manager class. The base returns `ALimenProceduralMapManager`. |
 `ALimenProceduralMapBuilder` | Spawns and destroys the manager, and receives `MapEntered` and `MapComplete`. See [Map Lifecycle](procedural-maps-system-map-lifecycle.md). |

The manager does not hold a reference to its builder, to its map data, or to its map id.

## Lifecycle & Data Flow

### 1. Spawn

At the start of a build, `MapBeginBuild` spawns the class with `SpawnActor`, passing only the class. The manager therefore gets the default transform and no owner.

The manager's own `BeginPlay` can run during the spawn, before `GetMapManager` returns it and before `MapManagerCreated` is called.

After the spawn, the builder calls `MapManagerCreated(MapId, Manager)`. `Manager` is null if the class is null or the spawn failed, and the build is then abandoned. If the builder ends play during the spawn, the new manager is destroyed and `MapManagerCreated` is not called.

### 2. Map Built

When your `StartBuildingMap` reports success, `MapFinishBuild`:

1. Binds a listener to each manager delegate.
2. Marks the map built.
3. Calls `MapBuilt(Map)` on the manager. The base implementation only asserts that `Map` is not null.

### 3. Notifications

`NotifyMapEntered()` and `NotifyMapComplete()` each increment a counter and broadcast their delegate. The builder's listener then calls `MapEntered(MapId)` or `MapComplete(MapId)`, but only if all of these hold:

* the builder still exists and has not ended play;
* the manager still exists;
* the map is built;
* the manager is still the current one for that map.

This stops a destroyed or replaced manager from reporting on a rebuilt map. The listeners are bound before `MapBuilt` is called, so a notification raised from `MapBuilt` reaches the builder.

`HasEnteredMap()` and `HasCompletedMap()` return `true` once the matching notify method has been called at least once. The header comments say "more than once", but the code tests for a count greater than zero.

### 4. Teardown

The builder destroys the manager when:

* the build reports failure;
* a destroy operation succeeds;
* the builder runs `EndPlay`.

A rebuild spawns a new manager with zeroed counters and no external listeners.

## Finding the Builder

`GetMapBuilder<T>()` looks up a gameplay manager of class `T` in the world through `ALimenGameplayManager::GetGameplayManager` and casts it. It returns `nullptr` if there is none.

It is a **world search, not a stored link**. It returns the first matching actor, which might not be the builder that spawned this manager. If a world has several builders, pass the builder or map id to the manager from `MapManagerCreated`.

<!-- TODO: verify the lookup order of ALimenGameplayManager::GetGameplayManager; it is implemented in LimenCore, not in ProceduralMaps -->

The calling `.cpp` file must include `MapBuilders/LimenProceduralMapBuilder.h`, because the manager header only forward-declares the builder.

## Decoupling & Extension Points

| Member | Purpose |
| :--- | :--- |
| `MapBuilt(Map)` | Virtual. Set up triggers and objectives from the data. Call `Super`. |
| `NotifyMapEntered()` / `NotifyMapComplete()` | Virtual. Raise the events. Call `Super` so the counter and delegate are updated. |
| `GetMapEnteredDelegate()` / `GetMapCompleteDelegate()` | Let other systems listen directly. |
| `ALimenProceduralMapBuilder::MapEntered` / `MapComplete` | React on the builder, with the map id. |

The delegates are returned by reference. Do not call `Clear()` on them, which would also remove the builder's listeners. Call the notify methods instead of broadcasting the delegates, so that the counters stay correct.

## Limitations & Edge Cases

* **Early notifications are lost.** The builder starts listening only when the build succeeds. A notification raised while content is still being spawned updates the counter but never reaches the builder.
* **No de-duplication.** Every call broadcasts again. Guard with `HasEnteredMap()` or `HasCompletedMap()` if an event must happen once.
* **No Blueprint access to the events.** The notify methods are not `UFUNCTION`s and the delegates are native. A Blueprint subclass cannot raise them unless your C++ subclass exposes a wrapper.
* **No replication.** The module adds no replication to the manager. In multiplayer, send the events to other machines yourself.
* **The counters are `uint16`.** They wrap to zero after 65,535 increments.
* **Destroying from inside a notification.** `MapComplete` runs while the manager is still broadcasting. Deferring `DestroyMap` to the next tick avoids tearing down the manager on its own call stack. A destroy requested during `MapBuilt` is ignored outright, because the build is still pending.

## Related

* [Quick Start: Map Manager](procedural-maps-quickstart-map-manager.md)
* [Module Overview](procedural-maps-overview.md)
* API: [`ALimenProceduralMapManager`](procedural-maps-api-alimen-procedural-map-manager.md)
