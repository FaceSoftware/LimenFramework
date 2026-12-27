# ALimenProceduralMapBuilder

 | |
 :--- | :--- |
 **Module** | `ProceduralMaps` |
 **Header** | `#include "MapBuilders/LimenProceduralMapBuilder.h"` |
 **Inherits** | `ALimenGameplayManager` |
 **Reflection** | `UCLASS(Abstract, NotBlueprintable)` |

## Purpose & Role

`ALimenProceduralMapBuilder` owns the lifecycle of the map instances managed by one gameplay manager actor. It resolves configured `FProceduralMapGroup` entries, loads their parameter assets, creates an algorithm object and asynchronously generates map data, and then delegates construction/destruction of actual world content to a concrete subclass. Map instances are tracked by `FGuid`; generated data can remain loaded while its world content is destroyed.

The base class does not build or destroy map content itself. A concrete C++ subclass must implement `StartBuildingMap` and `StartDestroyingMap` and invoke the supplied completion callback. The base coordinates state transitions, creates/destroys `ALimenProceduralMapManager` actors, guards late callbacks with operation IDs, and exposes native lifecycle delegates. It is an actor with ticking and replication disabled by its constructor.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `MapCollections` | `TArray<FProceduralMapGroup>` | Default-initialized array | `EditDefaultsOnly, Category = "Map Builder"` | Editor-configured named groups of soft parameter-asset references. The builder synchronously loads the selected asset when `LoadMap` is called. |

Other state, including active map instances, callback delegate storage, lifecycle delegates, and the cumulative built count, is private and is not exposed as a reflected property.

## Functions

### `ALimenProceduralMapBuilder`
```cpp
explicit ALimenProceduralMapBuilder(
    const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ only.
* **Parameters:** `ObjectInitializer` — Unreal actor object initializer, defaulting to `FObjectInitializer::Get()`.
* **Returns:** None.
* **Behavior:** Disables ticking and replication, initializes the cumulative built count to zero, and binds the internal algorithm-completion delegate to `AlgorithmFinish`.

### `NotifyActorRegistry`
```cpp
virtual void NotifyActorRegistry(const FGameplayTag& Id, AActor* Actor) override;
```
* **Specifiers:** C++ only; override.
* **Parameters:** `Id` and `Actor` — registry notification data forwarded to the base gameplay manager.
* **Returns:** None.
* **Behavior:** Calls the superclass implementation. The current implementation does not forward the registry data to map managers.

### `AddMapCollection` — copy
```cpp
void AddMapCollection(const FProceduralMapGroup& Collection);
```
* **Specifiers:** C++ only.
* **Parameters:** `Collection` — group to register.
* **Returns:** None.
* **Behavior:** Appends a copy to `MapCollections`. It does not check for duplicate group names.

### `AddMapCollection` — move
```cpp
void AddMapCollection(FProceduralMapGroup&& Collection);
```
* **Specifiers:** C++ only.
* **Parameters:** `Collection` — rvalue group whose contents may be moved.
* **Returns:** None.
* **Behavior:** Appends the group using `MoveTempIfPossible`; it does not check for duplicate names.

### `ClearMapCollection`
```cpp
void ClearMapCollection();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empties all configured map groups. It does not unload or otherwise alter map instances that were already created from those groups.

### `LoadMap`
```cpp
FGuid LoadMap(const FName GroupName, const int32 Index);
```
* **Specifiers:** C++ only.
* **Parameters:** `GroupName` — configured group name; `Index` — zero-based entry in its `GroupMaps` array.
* **Returns:** A valid map ID if the newly created instance still exists after synchronous startup; otherwise an invalid GUID. Ending play, an invalid group/index, or a startup failure that removes the instance before return produces an invalid GUID.
* **Behavior:** Creates an instance record, calls `MapBeingLoad`, broadcasts the begin-load delegate, then synchronously loads the selected parameters asset and starts asynchronous generation. A failed asset/generation path removes the instance without broadcasting finish-load. A returned valid ID therefore does not guarantee that the map will become loaded.

### `BuildMap`
```cpp
void BuildMap(const FGuid& MapId);
```
* **Specifiers:** C++ only.
* **Parameters:** `MapId` — ID of a loaded, not-yet-built map.
* **Returns:** None.
* **Behavior:** Does nothing if play has ended, the ID is unknown, the map is not loaded, is already built, or another build/destroy operation is active. Otherwise it records a build operation ID, runs `MapBeginBuild` (which spawns the configured manager), requires that manager to be available, broadcasts begin-build, and invokes `StartBuildingMap` through the internal callback-guarded path. A missing manager aborts after invalidating the operation ID.

### `DestroyMap`
```cpp
void DestroyMap(const FGuid& MapId);
```
* **Specifiers:** C++ only.
* **Parameters:** `MapId` — ID of a currently built map.
* **Returns:** None.
* **Behavior:** Ignores unknown, unbuilt, ending-play, or busy instances. For an accepted request, records a destroy-operation ID, calls `MapBeginDestroy`, broadcasts begin-destroy, and delegates content destruction to `StartDestroyingMap`. On successful completion the map data remains loaded but its built state and manager are cleared.

### `UnloadMap`
```cpp
void UnloadMap(const FGuid& MapId);
```
* **Specifiers:** C++ only.
* **Parameters:** `MapId` — ID of a loaded map whose content is not built and which has no active build/destroy operation.
* **Returns:** None.
* **Behavior:** Returns without action if the request is invalid, play is ending, or the instance is built/busy. Otherwise it marks the instance as unloading, calls `MapBeginUnload`, broadcasts begin-unload, removes the instance, calls `MapFinishUnload`, and broadcasts finish-unload. The unloading flag blocks re-entrant lifecycle operations while the hook and begin-unload listeners run; removal is synchronous.

### `IsMapLoaded`
```cpp
bool IsMapLoaded(const FGuid& MapId) const;
```
* **Specifiers:** C++ only.
* **Parameters:** `MapId` — map instance to query.
* **Returns:** `true` if the instance exists and its generation completed successfully; otherwise `false`.
* **Behavior:** Looks up the instance and returns its loaded flag.

### `IsMapBuilt`
```cpp
bool IsMapBuilt(const FGuid& MapId) const;
```
* **Specifiers:** C++ only.
* **Parameters:** `MapId` — map instance to query.
* **Returns:** `true` if the instance exists and its world content is marked built; otherwise `false`.
* **Behavior:** Looks up the instance and returns its built flag.

### `DoesMapExist`
```cpp
bool DoesMapExist(const FName GroupName, const int32 Index) const;
```
* **Specifiers:** C++ only.
* **Parameters:** `GroupName` — group name; `Index` — candidate array index.
* **Returns:** `true` if the first group with that name contains a valid entry at the index.
* **Behavior:** Finds the first group whose name matches `GroupName`, then checks `Index` against that group's `GroupMaps`. Duplicate names are not rejected; later same-named groups are not considered.

### `GetCollectionMapCount`
```cpp
int32 GetCollectionMapCount(const FName& CollectionName) const;
```
* **Specifiers:** C++ only.
* **Parameters:** `CollectionName` — group to query.
* **Returns:** The number of entries in the first matching group, or zero if none exists.
* **Behavior:** Finds a group by its name and returns `GroupMaps.Num()`.

### `GetMapManager<T>`
```cpp
template<typename T = ALimenProceduralMapManager>
T* GetMapManager(const FGuid& MapId) const;
```
* **Specifiers:** C++ only; inline template.
* **Parameters:** `T` — manager type derived from `ALimenProceduralMapManager`; `MapId` — instance to query.
* **Returns:** The stored manager cast to `T`, or `nullptr` if the instance or manager is unavailable or the cast fails.
* **Behavior:** A compile-time `static_assert` enforces the base-class constraint, then the instance's strong manager reference is cast.

### `GetMapAlgorithm<T>`
```cpp
template<typename T = ULimenMapAlgorithm>
T* GetMapAlgorithm(const FGuid& MapId) const;
```
* **Specifiers:** C++ only; inline template.
* **Parameters:** `T` — algorithm type derived from `ULimenMapAlgorithm`; `MapId` — instance to query.
* **Returns:** The stored algorithm cast to `T`, or `nullptr` if unavailable or incompatible.
* **Behavior:** Performs a compile-time base-class check, looks up the instance, and casts its algorithm reference.

### `GetMapGenerationParameters<T>`
```cpp
template<typename T = UProceduralMapParameters>
T* GetMapGenerationParameters(const FGuid& MapId) const;
```
* **Specifiers:** C++ only; inline template.
* **Parameters:** `T` — parameters type derived from `UProceduralMapParameters`; `MapId` — instance to query.
* **Returns:** The retained parameters asset cast to `T`, or `nullptr` if unavailable or incompatible.
* **Behavior:** Performs a compile-time base-class check, looks up the instance, and casts its parameters pointer.

### `GetMapData<T>`
```cpp
template<typename T = ULimenProceduralMap>
T* GetMapData(const FGuid& MapId) const;
```
* **Specifiers:** C++ only; inline template.
* **Parameters:** `T` — map-data type derived from `ULimenProceduralMap`; `MapId` — instance to query.
* **Returns:** The generated data cast to `T`, or `nullptr` if unavailable or incompatible.
* **Behavior:** Performs a compile-time base-class check, looks up the instance, and casts its retained map-data pointer. The data remains available after `DestroyMap` until `UnloadMap`.

### `GetLoadedMapsData`
```cpp
TArray<TWeakObjectPtr<ULimenProceduralMap>> GetLoadedMapsData() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Weak pointers for map data in every instance whose loaded flag is true.
* **Behavior:** Builds a new array from loaded instances; callers do not receive owning references and must check weak-pointer validity before use.

### `GetBuiltMapsData`
```cpp
TArray<TWeakObjectPtr<ULimenProceduralMap>> GetBuiltMapsData() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Weak pointers for map data in every instance whose built flag is true.
* **Behavior:** Builds a new array from built instances; the returned pointers do not extend object lifetime.

### `GetMapsBuilt`
```cpp
int32 GetMapsBuilt() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The cumulative number of successful builds since this builder instance started.
* **Behavior:** Returns the count incremented by `MapFinishBuild`; destroying or unloading a map does not decrement it.

### Lifecycle delegate accessors
```cpp
FOnMapUpdate& GetOnMapBeginBuild();
FOnMapUpdate& GetOnMapFinishBuild();
FOnMapUpdate& GetOnMapBeginLoad();
FOnMapUpdate& GetOnMapFinishLoad();
FOnMapUpdate& GetOnMapLoadFailed();
FOnMapUpdate& GetOnMapBeginUnload();
FOnMapUpdate& GetOnMapFinishUnload();
FOnMapUpdate& GetOnMapBeginDestroy();
FOnMapUpdate& GetOnMapFinishDestroy();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Mutable references to the corresponding native multicast delegates.
* **Behavior:** Each accessor returns the builder's stored delegate so clients can bind listeners. Exact broadcast points and failure behavior are listed in **Delegates & Events**. `GetOnMapLoadFailed` is broadcast after the failed map instance is removed, and may fire before `LoadMap` returns when failure is detected synchronously.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ only; protected Unreal lifecycle override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Clears the ending-play flag, rebinds the algorithm completion delegate, calls the superclass, then in editor builds checks each configured soft map reference with `ensureMsgf`. This is a diagnostic check, not a runtime asset load.

### `EndPlay`
```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** C++ only; protected Unreal lifecycle override.
* **Parameters:** `EndPlayReason` — reason supplied by Unreal.
* **Returns:** None.
* **Behavior:** Sets the ending flag, unbinds algorithm completion, moves all instances out of the tracking map, cancels their active generation algorithms, destroys their manager actors, and calls the superclass. It does not call `StartDestroyingMap` for built content. A subsequent `BeginPlay` on the same actor clears the ending flag and rebinds the completion delegate.

### `MapBeingLoad`
```cpp
virtual void MapBeingLoad(const FGuid& MapId);
```
* **Specifiers:** C++ only; protected virtual hook.
* **Parameters:** `MapId` — instance beginning its load transition.
* **Returns:** None.
* **Behavior:** Base implementation asserts that the instance is not already loaded. Called before the begin-load delegate and generation setup.

### `MapFinishLoad`
```cpp
virtual void MapFinishLoad(const FGuid& MapId, ULimenProceduralMap* Map);
```
* **Specifiers:** C++ only; protected virtual hook.
* **Parameters:** `MapId` — instance completing load; `Map` — valid generated data.
* **Returns:** None.
* **Behavior:** Asserts the instance is not already loaded, stores a strong reference to the map data, and sets its loaded flag. The successful asynchronous generation handler calls this before broadcasting finish-load.

### `MapBeginBuild`
```cpp
virtual void MapBeginBuild(const FGuid& MapId, ULimenProceduralMap* Map);
```
* **Specifiers:** C++ only; protected virtual hook.
* **Parameters:** `MapId` — loaded instance starting build; `Map` — its generated data.
* **Returns:** None.
* **Behavior:** Asserts the map is not already built and looks up the instance. If its parameters provide a manager class, spawns that actor in the builder's world and retains it, then calls `MapManagerCreated` with the resulting pointer (which may be null if no class was returned).

### `MapFinishBuild`
```cpp
virtual void MapFinishBuild(const FGuid& MapId, ULimenProceduralMap* Map);
```
* **Specifiers:** C++ only; protected virtual hook.
* **Parameters:** `MapId` — instance whose build succeeded; `Map` — generated data passed through the build completion callback.
* **Returns:** None.
* **Behavior:** Asserts the instance was not already built and requires its manager to exist. It binds weak-reference-guarded manager entry/completion listeners, increments the cumulative build count, marks the instance built, and calls `MapBuilt` on its manager.

### `MapBeginDestroy`
```cpp
virtual void MapBeginDestroy(const FGuid& MapId, ULimenProceduralMap* Map);
```
* **Specifiers:** C++ only; protected virtual hook.
* **Parameters:** `MapId` — instance beginning destruction; `Map` — its generated map data.
* **Returns:** None.
* **Behavior:** Base implementation asserts that the instance is currently built.

### `MapFinishDestroy`
```cpp
virtual void MapFinishDestroy(const FGuid& MapId, ULimenProceduralMap* Map);
```
* **Specifiers:** C++ only; protected virtual hook.
* **Parameters:** `MapId` — instance whose content was destroyed; `Map` — its generated map data.
* **Returns:** None.
* **Behavior:** Asserts that the instance is built, clears its built flag, moves out the manager reference, and destroys that manager if valid. Generated data remains loaded.

### `MapBeginUnload`
```cpp
virtual void MapBeginUnload(const FGuid& MapId);
```
* **Specifiers:** C++ only; protected virtual hook.
* **Parameters:** `MapId` — loaded instance beginning unload.
* **Returns:** None.
* **Behavior:** Base implementation asserts that the map is loaded.

### `MapFinishUnload`
```cpp
virtual void MapFinishUnload(const FGuid& MapId);
```
* **Specifiers:** C++ only; protected virtual hook.
* **Parameters:** `MapId` — instance ID just removed from tracking.
* **Returns:** None.
* **Behavior:** Base implementation asserts that the ID is no longer loaded.

### `MapManagerCreated`
```cpp
virtual void MapManagerCreated(const FGuid& MapId,
                               ALimenProceduralMapManager* MapManager);
```
* **Specifiers:** C++ only; protected virtual extension hook.
* **Parameters:** `MapId` — associated map; `MapManager` — spawned manager, possibly null if parameters selected no class.
* **Returns:** None.
* **Behavior:** Empty in the base implementation; called by `MapBeginBuild` after attempting to spawn the manager.

### `MapEntered`
```cpp
virtual void MapEntered(const FGuid& MapId);
```
* **Specifiers:** C++ only; protected virtual extension hook.
* **Parameters:** `MapId` — map whose manager reported entry.
* **Returns:** None.
* **Behavior:** Empty in the base implementation. The builder invokes it from the manager's entered-map delegate only while the same manager remains attached to a built map.

### `MapComplete`
```cpp
virtual void MapComplete(const FGuid& MapId);
```
* **Specifiers:** C++ only; protected virtual extension hook.
* **Parameters:** `MapId` — map whose manager reported completion.
* **Returns:** None.
* **Behavior:** Empty in the base implementation. The builder invokes it from the manager's completion delegate only while the same manager remains attached to a built map.

### `StartBuildingMap`
```cpp
virtual void StartBuildingMap(const FGuid& MapId,
                              const FMapBuildCallback& FinishCallback) = 0;
```
* **Specifiers:** C++ only; private pure virtual extension point.
* **Parameters:** `MapId` — loaded map to construct; `FinishCallback` — callback with signature `void(bool bSuccess, ULimenProceduralMap* Map)` that must be invoked when construction finishes.
* **Returns:** None.
* **Behavior:** Implement world-content creation in a concrete builder. The base lifecycle accepts only the callback matching the currently active operation ID; failure clears the operation and destroys the manager spawned for that attempt.

### `StartDestroyingMap`
```cpp
virtual void StartDestroyingMap(const FGuid& MapId,
                                const FMapBuildCallback& FinishCallback) = 0;
```
* **Specifiers:** C++ only; private pure virtual extension point.
* **Parameters:** `MapId` — built map whose world content should be removed; `FinishCallback` — callback with signature `void(bool bSuccess, ULimenProceduralMap* Map)` that must be invoked when destruction finishes.
* **Returns:** None.
* **Behavior:** Implement removal of world content in a concrete builder. A successful current operation clears built state and destroys the manager; failure leaves the map built and makes it eligible for another destroy attempt.

## Delegates & Events

All lifecycle delegates have signature `FOnMapUpdate(const FGuid& MapId)` and are native C++ multicast delegates.

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnMapBeginLoad` | `void(const FGuid&)` | After `MapBeingLoad`, before loading parameters and starting generation. |
| `OnMapFinishLoad` | `void(const FGuid&)` | Only after a successful asynchronous generation callback has stored map data. Failed loads remove the instance without this event. |
| `OnMapBeginBuild` | `void(const FGuid&)` | After manager creation and validation, immediately before dispatching `StartBuildingMap`. |
| `OnMapFinishBuild` | `void(const FGuid&)` | After a successful, still-current build callback and `MapFinishBuild`. |
| `OnMapBeginDestroy` | `void(const FGuid&)` | After `MapBeginDestroy`, immediately before dispatching `StartDestroyingMap`. |
| `OnMapFinishDestroy` | `void(const FGuid&)` | After a successful, still-current destroy callback and `MapFinishDestroy`. |
| `OnMapBeginUnload` | `void(const FGuid&)` | After `MapBeginUnload`, immediately before removing the instance. |
| `OnMapFinishUnload` | `void(const FGuid&)` | After the instance is removed and `MapFinishUnload` runs. |

## Lifecycle & Usage Notes

Each instance retains its parameters, algorithm, generated map data, and manager with strong UObject pointers. The algorithm performs generation on a worker thread and returns successful completion to the game thread; failures detected before worker startup are reported through the algorithm's deferred failure callback. Build/destroy operations capture per-operation GUIDs and weak builder references so late or duplicate callbacks are ignored. Calls are actor/world lifecycle operations and should be made in a valid world context; the builder does not replicate state.

`EndPlay` cancels generation and destroys manager actors, but it does not call the subclass's content-destruction hook. A subclass that creates actors, components, or other world resources must arrange their cleanup independently. If the actor begins play again, `BeginPlay` clears the ending flag and rebinds the generation completion callback.

<!-- BUG: EndPlay retires map instances without calling StartDestroyingMap, so built content is not cleaned up by the base builder. -->
<!-- BUG: A failed load removes the map instance without a finish-load notification; depending on whether failure is detected synchronously or by the later algorithm callback, LoadMap may return an invalid ID or a previously returned valid ID. -->

```cpp
// In a concrete ALimenProceduralMapBuilder subclass:
void StartBuildingMap(const FGuid& MapId, const FMapBuildCallback& FinishCallback) override
{
    ULimenProceduralMap* Data = GetMapData(MapId);
    const bool bBuilt = BuildWorldContentFrom(Data);
    FinishCallback(bBuilt, Data);
}
```

`BuildWorldContentFrom` above represents project-specific code, not a ProceduralMaps API. The subclass must also provide the corresponding destruction implementation and ensure callbacks report success only after its content operation is actually complete.

## Related
* [Map Lifecycle](procedural-maps-system-map-lifecycle.md)
* [Quick Start: Map Lifecycle](procedural-maps-quickstart-map-lifecycle.md)
* [FProceduralMapGroup API](procedural-maps-api-fprocedural-map-group.md)
* [ALimenProceduralMapManager API](procedural-maps-api-alimen-procedural-map-manager.md)
* [ULimenMapAlgorithm API](procedural-maps-api-ulimen-map-algorithm.md)