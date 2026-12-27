# ULimenMapAlgorithm

 | |
 :--- | :--- |
 **Module** | `ProceduralMaps` |
 **Header** | `#include "MapBuildAlgorithms/LimenMapAlgorithm.h"` |
 **Inherits** | `UObject`, `FRunnable` |
 **Reflection** | `UCLASS(NotBlueprintable, NotBlueprintType)` |

## Purpose & Role

`ULimenMapAlgorithm` is the base for a map-data generator. A concrete subclass selects a `ULimenProceduralMap` subclass and implements `GenerateMap`; the builder creates an algorithm object per map request and the algorithm creates the map UObject owned by that request. The asynchronous overload executes generation on an `FRunnableThread` and delivers its result through a native callback. A synchronous overload runs the same generation hook on its calling thread.

This class owns request state while generation is active, including strong references to the parameters and generated map. Generation requests are serialized per algorithm instance: preparing a new request first cancels and joins an existing worker. Use distinct algorithm instances for independent requests, as the builder does. The generator implementation must poll cancellation where long-running work can be interrupted and should avoid unsafe game-thread-only UObject/world operations on the worker.

## Properties

This class declares no public or protected properties. Request references, identifiers, callback state, cancellation flag, generation serial, and worker thread are private implementation state.

## Functions

### `ULimenMapAlgorithm`
```cpp
ULimenMapAlgorithm();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Constructs an algorithm with no active generation request; the implementation performs no additional setup.

### `BeginDestroy`
```cpp
virtual void BeginDestroy() override;
```
* **Specifiers:** C++ only; UObject override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls `CancelGeneration` to stop and join active worker activity, then calls `Super::BeginDestroy`.

### `CreateMap` — asynchronous
```cpp
void CreateMap(const FGuid& MapId, const UProceduralMapParameters* MapParameters,
               FAlgorithmFinish& FinishCallback);
```
* **Specifiers:** C++ only.
* **Parameters:** `MapId` — must be a valid GUID; `MapParameters` — must be a valid parameters object; `FinishCallback` — delegate copied and retained for the request.
* **Returns:** None.
* **Behavior:** Cancels any previous request and validates this object, the map ID, parameters, generated-map class, and (in editor builds) asset data. On success it starts a worker thread to call `GenerateMap`; `Exit` posts completion to the game thread, and the callback receives success, the request ID, and map data or `nullptr`. If validation or thread creation fails, the callback is scheduled through the core ticker for a later tick with failure and `nullptr`; it is not called inline by this overload.

### `CreateMap` — synchronous
```cpp
ULimenProceduralMap* CreateMap(const FGuid& MapId,
                               const UProceduralMapParameters* MapParameters);
```
* **Specifiers:** C++ only.
* **Parameters:** `MapId` — must be valid; `MapParameters` — must be a valid parameters object.
* **Returns:** The generated map if setup and generation succeed and cancellation was not requested; otherwise `nullptr`.
* **Behavior:** Prepares a request, calls `GenerateMap` inline on the calling thread, releases the retained parameter reference, and returns map data only if it remains valid and cancellation is not set. Request preparation requires the game thread because it calls `CancelGeneration`.

### `CancelGeneration`
```cpp
void CancelGeneration();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Asserts game-thread execution, sets the cooperative stop flag, waits for and releases a worker thread if present, advances the request serial, unbinds the completion delegate, and releases retained map and parameter references. The asynchronous completion callback is suppressed.

### `CreateMap<T>`
```cpp
template<typename T>
T* CreateMap(const FGuid& MapId, const UProceduralMapParameters* MapParameters);
```
* **Specifiers:** C++ only; inline template.
* **Parameters:** `T` — expected map type, derived from `ULimenProceduralMap`; request arguments are passed to the synchronous overload.
* **Returns:** The generated map cast to `T`, or `nullptr` if generation fails or the generated map is not of type `T`.
* **Behavior:** Calls the synchronous overload and applies `Cast<T>`, preserving its nullable failure behavior.

### `GetGeneratedMapClass`
```cpp
virtual TSubclassOf<ULimenProceduralMap> GetGeneratedMapClass() const = 0;
```
* **Specifiers:** C++ only; pure virtual.
* **Parameters:** None.
* **Returns:** The concrete map-data class created for each request.
* **Behavior:** A subclass must return a non-null, concrete `ULimenProceduralMap` class. Request preparation rejects abstract, deprecated, or superseded classes.

### `IsCancellationRequested`
```cpp
bool IsCancellationRequested() const;
```
* **Specifiers:** C++ only; protected inline helper.
* **Parameters:** None.
* **Returns:** The current atomic cancellation flag.
* **Behavior:** Lets a long-running `GenerateMap` override poll for cancellation and stop promptly. A cancellation request does not forcibly interrupt generator code.

### `GenerateMap`
```cpp
virtual void GenerateMap(const UProceduralMapParameters* MapParameters,
                         ULimenProceduralMap* OutGeneratedMap) = 0;
```
* **Specifiers:** C++ only; protected pure virtual.
* **Parameters:** `MapParameters` — retained request settings; `OutGeneratedMap` — newly created object of the class returned by `GetGeneratedMapClass`, to be populated by the subclass.
* **Returns:** None.
* **Behavior:** Implements the actual map-data generation. The asynchronous path runs it on the worker thread and the synchronous path runs it on the calling thread. It must not depend on execution always being on the game thread.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `FAlgorithmFinish` | `void(bool bSuccess, const FGuid& MapId, ULimenProceduralMap* Map)` | Successful worker completion is posted to the game thread; invalid setup and thread-creation failure are delivered on a later core-ticker tick. Cancellation and stale completion serials suppress delivery. |

## Lifecycle & Usage Notes

`PrepareGeneration` calls `CancelGeneration` before validating any new request, so starting and cancelling requests must be done on the game thread. The algorithm keeps the generated object alive with a strong UObject pointer through callback delivery. Worker execution may only cooperatively stop: `Stop` sets an atomic flag, while `CancelGeneration` joins the worker before clearing state. The map-generation callback is moved out of the object before user code is invoked, allowing a callback to start a subsequent request safely.

```cpp
ULimenMapAlgorithm::FAlgorithmFinish Finish;
Finish.BindLambda([](bool bSuccess, const FGuid& MapId, ULimenProceduralMap* Map)
{
    // Handle successful generation on the game thread.
});
Algorithm->CreateMap(MapId, Parameters, Finish);
```

Successful worker completion is delivered on the game thread. Failed setup is deferred through the core ticker, rather than invoked inline by `CreateMap`. If generation may take substantial time, regularly poll `IsCancellationRequested()` from the generator implementation.

## Related
* [Map Generation](procedural-maps-system-map-generation.md)
* [Quick Start: Map Generation](procedural-maps-quickstart-map-generation.md)
* [UProceduralMapParameters API](procedural-maps-api-u-procedural-map-parameters.md)
* [ULimenProceduralMap API](procedural-maps-api-ulimen-procedural-map.md)