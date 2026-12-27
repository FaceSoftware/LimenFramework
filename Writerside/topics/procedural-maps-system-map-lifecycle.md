# Map Lifecycle

 | |
 :--- | :--- |
 **Module** | `ProceduralMaps` |
 **Entry Point** | `ALimenProceduralMapBuilder` |
 **Dependencies** | `Core`, `CoreUObject`, `Engine`, `GameplayTags`, `LimenCore`, `ProceduralMaps` |

## Overview & Problem Solved

A procedural map passes through several stages, some of which finish later: generating its data, spawning its content, removing that content, and releasing the data. `ALimenProceduralMapBuilder` tracks those stages for any number of maps, each identified by an `FGuid`, and rejects calls that are out of order.

Use it when you want content in the world. If you only need generated data, call an algorithm directly as described in [Map Generation](procedural-maps-system-map-generation.md).

The builder does not spawn map content itself. You implement `StartBuildingMap` and `StartDestroyingMap` in a subclass.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenProceduralMapBuilder`](procedural-maps-api-alimen-procedural-map-builder.md) | Abstract actor derived from [`ALimenGameplayManager`](limen-core-api-limen-gameplay-manager.md). Owns every map instance. |
 [`FProceduralMapGroup`](procedural-maps-api-fprocedural-map-group.md) | A `GroupName` and an array of soft references to parameter assets. A map is addressed by group name and index. |
 `FMapInstance` (private) | Per-map state: group, index, parameters, algorithm, data, manager, `bIsLoaded`, `bIsBuilt`, `bIsUnloading`, and the ids of the pending build or destroy operation. |
 `FOnMapUpdate` | Native multicast delegate `(const FGuid& MapId)`, used for all nine lifecycle notifications. |
 `FMapBuildCallback` | `TFunction<void(bool bSuccess, ULimenProceduralMap* Map)>` that your overrides call when they finish. |
 [Map Manager](procedural-maps-system-map-manager.md) | An actor spawned for each built map. |

### Actor Setup

The constructor disables ticking and replication (`bCanEverTick = false`, `bTickEvenWhenPaused = false`, `bReplicates = false`) and binds the generation callback.

Startup behavior inherited from `ALimenGameplayManager` runs in `PostInitializeComponents`. Keep one builder of each class per world: in a game world, a builder that finds another of its class logs an error and is destroyed on the next tick.

<!-- TODO: verify the duplicate-manager behavior; it is implemented in LimenCore, not in ProceduralMaps -->

The class is declared `Abstract, NotBlueprintable`. Derive in C++. `MapCollections` is `EditDefaultsOnly`, so to fill it in the editor, mark your subclass `Blueprintable` and create a Blueprint from it. Otherwise call `AddMapCollection` at runtime.

## Lifecycle & Data Flow

### Map States

| State | Meaning | Allowed next call |
| :--- | :--- | :--- |
| Loading | Instance exists, data not ready. | None. |
| Unloading | `UnloadMap` has started. | None. |
| Loaded | `IsMapLoaded` is true. | `BuildMap`, `UnloadMap` |
| Building | A build operation is pending. | None. |
| Built | `IsMapLoaded` and `IsMapBuilt` are true. | `DestroyMap` |
| Destroying | A destroy operation is pending. `IsMapBuilt` stays true. | None. |

A call made in the wrong state returns without any effect, log, or delegate.

### 1. Initialization

Register collections through class defaults or `AddMapCollection`. There are two overloads, one that copies and one that moves. `ClearMapCollection` removes them all.

`BeginPlay` clears the ending flag and binds the generation callback again, so a builder that has run `EndPlay` works again when it begins play again, for example after its streaming level is hidden and shown.

In editor builds, `BeginPlay` also raises an `ensure` for each empty soft reference. It checks only that a path is set, not that the asset loads.

`LoadMap` and the other operations do not require `BeginPlay` to have run.

### 2. Loading

`LoadMap(GroupName, Index)`:

1. Returns an invalid `FGuid`, without broadcasting anything, if the builder has ended play or `DoesMapExist` is false.
2. Creates a new id and map instance.
3. Calls `MapBeingLoad`, then broadcasts `OnMapBeginLoad`.
4. Loads the parameter asset **synchronously** with `LoadSynchronous()`, which can stall the game thread.
5. In editor builds, runs `IsDataValid` on the parameters.
6. Asks the parameters for the algorithm class. Null, the base `ULimenMapAlgorithm`, abstract, deprecated, and outdated classes are rejected.
7. Creates the algorithm with the builder as outer and starts [asynchronous generation](procedural-maps-system-map-generation.md).
8. Returns the id, or an invalid `FGuid` if the instance has already been removed.

When generation succeeds, the builder calls `MapFinishLoad`, which stores the data and sets `bIsLoaded`, then broadcasts `OnMapFinishLoad`.

When anything from step 4 onwards fails, the instance is removed and then `OnMapLoadFailed` is broadcast. Queries for the id already return nothing. The timing depends on where the failure happens:

| Failure | Reported | `LoadMap` returns |
| :--- | :--- | :--- |
| Asset does not load, fails editor validation, or selects a rejected algorithm class | Before `LoadMap` returns | An invalid id |
| The algorithm rejects the request, for example because of its map class, or cannot create its thread | On a later tick | The valid id |
| A result arrives without a valid map | When the result is delivered | The valid id |

Subscribe before calling `LoadMap`. To match an early failure with its request, record the id passed to `OnMapBeginLoad`.

### 3. Building

`BuildMap(MapId)` requires a loaded, unbuilt map with no pending operation.

1. Records a new build operation id.
2. Calls `MapBeginBuild`, which spawns the manager class returned by the parameters and then calls `MapManagerCreated`. It looks the instance up again after spawning, so the manager's `BeginPlay` can safely load more maps.
3. If there is no manager, because the class is null or the spawn failed, or the builder ended play during the spawn, the operation is abandoned silently.
4. Broadcasts `OnMapBeginBuild`.
5. Calls your `StartBuildingMap` with a completion callback.

The callback is ignored if the builder is gone or ending play, the map no longer exists, the operation id does not match, or the map is already built. This makes late and duplicate calls harmless.

| Callback arguments | Result |
| :--- | :--- |
| `bSuccess == false`, or `Map` not valid | The manager is destroyed, the map stays loaded, and no delegate is broadcast. You can call `BuildMap` again. |
| `bSuccess == true` and `Map` valid | `MapFinishBuild` runs, then `OnMapFinishBuild` is broadcast. |

`MapFinishBuild` binds the manager's delegates, increments the built count, sets `bIsBuilt`, and calls `ALimenProceduralMapManager::MapBuilt(Map)`. The `Map` you pass to the callback is what the manager receives. It does not replace the data the builder stored at load time, so pass `GetMapData(MapId)`.

The build operation is still pending while `MapBuilt` runs, so `DestroyMap` called from there is ignored.

The builder does not call `StartDestroyingMap` after a failed build. Remove any partially spawned content before you report failure.

### 4. Destroying

`DestroyMap(MapId)` requires a built map with no pending operation.

1. Records a new destroy operation id.
2. Calls `MapBeginDestroy`, then broadcasts `OnMapBeginDestroy`.
3. Calls your `StartDestroyingMap` with a completion callback.

Stale and duplicate callbacks are ignored in the same way as for builds. The `Map` argument is not checked.

| `bSuccess` | Result |
| :--- | :--- |
| `false` | The map stays built, its manager survives, and no delegate is broadcast. |
| `true` | `MapFinishDestroy` clears `bIsBuilt` and destroys the manager, then `OnMapFinishDestroy` is broadcast. |

The data stays loaded, so the same map can be built again.

### 5. Unloading

`UnloadMap(MapId)` requires a loaded, unbuilt map with no pending operation.

It first sets `bIsUnloading`, so `BuildMap`, `DestroyMap` and `UnloadMap` calls made by unload listeners are ignored. It then calls `MapBeginUnload`, broadcasts `OnMapBeginUnload`, removes the instance, calls `MapFinishUnload`, and broadcasts `OnMapFinishUnload`. Removing the instance drops the builder's references to the parameters, algorithm, and data. By the time of the last two steps, queries for the id return nothing.

### 6. Teardown

`EndPlay`:

1. Sets the internal ending flag, which blocks new operations and late callbacks.
2. Unbinds the generation callback and moves all instances out of the registry.
3. For each instance, cancels generation and destroys the manager actor.

Cancellation blocks the game thread until each worker returns.

`EndPlay` does **not** call `StartDestroyingMap` and broadcasts no lifecycle delegate. Override `EndPlay` in your subclass and remove your content there.

Delegate listeners and map collections are kept. If you bind listeners in `BeginPlay`, remove them in `EndPlay` so that a second `BeginPlay` does not bind them twice. The built count is not reset either.

## Delegates

Each is returned by reference from a getter.

| Getter | Broadcast when |
| :--- | :--- |
| `GetOnMapBeginLoad()` | `LoadMap` has created the instance, before the asset is loaded. |
| `GetOnMapFinishLoad()` | Generation succeeded and the map is still loaded. |
| `GetOnMapLoadFailed()` | A load failed and its instance has been removed. Can fire before `LoadMap` returns. |
| `GetOnMapBeginBuild()` | The manager exists, before `StartBuildingMap`. |
| `GetOnMapFinishBuild()` | A build succeeded. |
| `GetOnMapBeginDestroy()` | A destroy started, before `StartDestroyingMap`. |
| `GetOnMapFinishDestroy()` | A destroy succeeded. |
| `GetOnMapBeginUnload()` | An unload started. |
| `GetOnMapFinishUnload()` | The instance has been removed. |

The pending operation is cleared before `OnMapFinishBuild` and `OnMapFinishDestroy`, so their listeners can start the next transition.

## Queries

| Method | Returns |
| :--- | :--- |
| `IsMapLoaded(MapId)` / `IsMapBuilt(MapId)` | State flags. `false` for unknown ids. |
| `DoesMapExist(Group, Index)` | Whether the first group with that name has that index. |
| `GetCollectionMapCount(Group)` | Size of the first group with that name, or 0. |
| `GetMapData<T>(MapId)` | Generated data, or `nullptr`. |
| `GetMapGenerationParameters<T>(MapId)` | Parameters asset, or `nullptr`. |
| `GetMapAlgorithm<T>(MapId)` | Algorithm, or `nullptr`. |
| `GetMapManager<T>(MapId)` | Manager, or `nullptr` when not building or built. |
| `GetLoadedMapsData()` / `GetBuiltMapsData()` | Weak pointers to the data of loaded or built maps. |
| `GetMapsBuilt()` | Number of successful builds over the builder's life. It never decreases. |

## Decoupling & Extension Points

| Virtual method | Call `Super`? | Purpose |
| :--- | :--- | :--- |
| `StartBuildingMap(MapId, Callback)` | No, pure virtual | Spawn the content. |
| `StartDestroyingMap(MapId, Callback)` | No, pure virtual | Remove the content. |
| `MapBeingLoad(MapId)` | Yes | Load started. |
| `MapFinishLoad(MapId, Map)` | Yes, it stores the data | Load finished. |
| `MapBeginBuild(MapId, Map)` | Yes, it spawns the manager | Build started. |
| `MapFinishBuild(MapId, Map)` | Yes, it marks the map built | Build finished. |
| `MapBeginDestroy(MapId, Map)` | Yes | Destroy started. |
| `MapFinishDestroy(MapId, Map)` | Yes, it destroys the manager | Destroy finished. |
| `MapBeginUnload(MapId)` / `MapFinishUnload(MapId)` | Yes | Unload. |
| `MapManagerCreated(MapId, Manager)` | Base is empty | Configure the manager. `Manager` can be null. |
| `MapEntered(MapId)` / `MapComplete(MapId)` | Base is empty | React to [manager notifications](procedural-maps-system-map-manager.md). |

The completion callback can be stored and called later, for example after streaming assets or spawning over several frames. Call it on the game thread: the registry has no locking.

`NotifyActorRegistry` forwards to the gameplay manager base. The source has a note that the data is not yet passed on to map managers.

## Limitations & Edge Cases

* **A callback that is never called** leaves the map in Building or Destroying until `EndPlay`.
* **A pending load cannot be cancelled** through the builder, because `UnloadMap` requires a loaded map. Calling `GetMapAlgorithm(MapId)->CancelGeneration()` stops the work but leaves the instance in the registry until `EndPlay`, with no failure delegate.
* **Only the first group of a name is used.** Maps in a later group with the same name cannot be loaded.
* **Re-entrant load hazard.** `LoadMap` broadcasts `OnMapBeginLoad` before it reads the instance and its collection again, and asserts if either is gone. Do not destroy the builder or change its collections from that delegate.
* **No replication.** Each machine runs its own builder, and map ids are generated locally. Synchronize parameters and seeds yourself.
* **No persistence.** Nothing here saves or restores maps.

<!-- BUG: LoadMap_Internal uses FindChecked and check(Group) after LoadMap broadcasts OnMapBeginLoad, so a listener that destroys the builder or clears collections asserts -->

## Related

* [Quick Start: Map Lifecycle](procedural-maps-quickstart-map-lifecycle.md)
* [Module Overview](procedural-maps-overview.md)
* API: [`ALimenProceduralMapBuilder`](procedural-maps-api-alimen-procedural-map-builder.md), [`FProceduralMapGroup`](procedural-maps-api-fprocedural-map-group.md)
