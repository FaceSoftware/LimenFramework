# Map Generation

 | |
 :--- | :--- |
 **Module** | `ProceduralMaps` |
 **Entry Point** | `ULimenMapAlgorithm` |
 **Dependencies** | `Core`, `CoreUObject`, `Engine`, `ProceduralMaps` |

## Overview & Problem Solved

Generating a layout can take long enough to stall a frame. This system runs your generator on a worker thread and hands the result back on the game thread, with cancellation and lifetime handling around it.

It produces **data only**: a `ULimenProceduralMap` object that you define. It does not spawn actors. Turning data into world content belongs to the [Map Lifecycle](procedural-maps-system-map-lifecycle.md) system.

You can use an algorithm in two ways:

* **Through a builder.** `ALimenProceduralMapBuilder` creates one algorithm per loaded map and drives it for you. This is the normal path.
* **Directly.** Create the algorithm yourself and call `CreateMap` when you only need the data, for example in a preview tool or a test.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`UProceduralMapParameters`](procedural-maps-api-u-procedural-map-parameters.md) | `UDataAsset` holding generation settings. Its virtual methods choose the algorithm class and the manager class. |
 [`ULimenMapAlgorithm`](procedural-maps-api-ulimen-map-algorithm.md) | `UObject` and `FRunnable`. Validates a request, creates the map object, runs `GenerateMap`, and delivers the result. |
 [`ULimenProceduralMap`](procedural-maps-api-ulimen-procedural-map.md) | Abstract `UObject` with no members. Derive from it to store generated content. |
 `ULimenMapAlgorithm::FAlgorithmFinish` | Single-cast native delegate `(bool bSuccess, const FGuid& MapId, ULimenProceduralMap* Map)`. |

The parameters asset names the algorithm, and the algorithm names the map class. Neither the builder nor the base algorithm knows your concrete types:

```text
UProceduralMapParameters::GetGenerationAlgorithm()  ->  ULimenMapAlgorithm subclass
ULimenMapAlgorithm::GetGeneratedMapClass()          ->  ULimenProceduralMap subclass
ULimenMapAlgorithm::GenerateMap(Parameters, Map)    ->  fills Map
```

The base `UProceduralMapParameters` returns `ULimenMapAlgorithm::StaticClass()` as its algorithm. The base algorithm cannot generate anything and is rejected, so **an asset of the base parameters class always fails**. You must derive from it.

`UProceduralMapParameters` declares no `UPROPERTY`. Add your seed, sizes and asset references in the subclass.

## Lifecycle & Data Flow

### 1. Initialization

Create the algorithm with `NewObject`. The constructor does nothing. There is no subsystem and no registration step.

You must keep a strong reference to the algorithm, such as a `UPROPERTY` or `TStrongObjectPtr`. If garbage collection destroys it during a request, `BeginDestroy` cancels the work and your callback never runs.

### 2. Request Validation

Both `CreateMap` overloads start with the same private `PrepareGeneration` step:

1. `CancelGeneration()` ends any previous request on this instance. This happens even if the new request is then rejected.
2. The request is rejected if:
    * the algorithm is being destroyed;
    * `MapId` is invalid;
    * `MapParameters` is null or invalid;
    * the algorithm's class is exactly `ULimenMapAlgorithm`.
3. `GetGeneratedMapClass()` must return a class that is not null, abstract, deprecated, or superseded by a newer version.
4. In editor builds only, `MapParameters->IsDataValid` must not return `Invalid`.
5. The id and parameters are stored, the map object is created with the algorithm as its outer, and the cancellation flag is cleared.

### 3. Asynchronous Execution

`CreateMap(MapId, Parameters, Callback)`:

1. Copies `Callback`. Rebinding your delegate afterwards does not redirect the result.
2. If validation fails, stores the copy and schedules a failure on the core ticker (`FTSTicker`).
3. Otherwise starts a thread named `MapGenerationThread`. If the thread cannot be created, it releases the map and parameters and schedules a failure the same way.
4. The worker calls `GenerateMap`, unless cancellation was already requested.
5. When the worker exits, it posts a task to the game thread.
6. The task does nothing if the algorithm is gone, the request was superseded or cancelled, or a stop was requested.
7. Otherwise it detaches the request state and calls the callback. `bSuccess` is true when the map object is still valid.

The callback never runs before `CreateMap` returns:

| Outcome | Delivered by | Arguments |
| :--- | :--- | :--- |
| Success | Game-thread task posted when the worker exits | `(true, MapId, Map)` |
| Rejected request or thread creation failure | Next core ticker tick | `(false, MapId, nullptr)` |
| Cancelled or superseded request | Never | |

The request state is detached before the callback runs, so you can start another request from inside it. Code that drives the engine manually, such as a test, must tick the core ticker or process game-thread tasks to receive results.

### 4. Synchronous Execution

`CreateMap(MapId, Parameters)` runs the same validation, then calls `GenerateMap` directly and returns the map. It returns `nullptr` if validation fails or a stop was requested.

`CreateMap<T>(MapId, Parameters)` casts that result with `Cast<T>`. It also returns `nullptr` if the generated map is not a `T`.

Call it from the game thread only, because the validation step calls `CancelGeneration`, which asserts `IsInGameThread()`.

### 5. Teardown

`CancelGeneration()`:

1. Asserts it is on the game thread.
2. Sets the stop flag.
3. **Blocks** until the worker thread finishes.
4. Increments an internal serial, so an already queued completion task is ignored.
5. Unbinds the callback and releases the map and parameters.

The cancelled request's callback is never called, not even with failure. This includes a failure that is still waiting for the next tick. `BeginDestroy` calls `CancelGeneration`, so destroying an active algorithm also blocks the game thread until `GenerateMap` returns.

Cancellation is cooperative. The thread is not killed. A long `GenerateMap` must poll `IsCancellationRequested()` and return early.

### Ownership of Objects

| Object | Held strongly by the algorithm | What you must do |
| :--- | :--- | :--- |
| Parameters (asynchronous) | Until completion or cancellation | Nothing. |
| Parameters (synchronous) | Until `GenerateMap` returns | Nothing. |
| Map (asynchronous) | Until just after the callback returns | Store a strong reference inside the callback. |
| Map (synchronous) | Until the next request or cancellation | Store a strong reference to the returned map. |

### Threading Rules for `GenerateMap`

During an asynchronous request `GenerateMap` runs off the game thread; during a synchronous one it runs on the game thread.

* Do not access the world, actors, or components.
* Read settings from the parameters object passed in, and do not modify the asset while a request is running.
* Write results to `OutGeneratedMap`. Treat other shared state as unsynchronized.
* Use your own seeded `FRandomStream` if you need repeatable output. The module supplies no random source.

The algorithm keeps the map object alive, but it does not synchronize access to its members. Do not read the map elsewhere until the completion callback runs.

## Decoupling & Extension Points

| Virtual method | Declared on | Purpose |
| :--- | :--- | :--- |
| `GetGenerationAlgorithm() const` | `UProceduralMapParameters` | Return your algorithm class. |
| `GetManagerClass() const` | `UProceduralMapParameters` | Return the [map manager](procedural-maps-system-map-manager.md) class. Used only by the builder. |
| `IsDataValid(...)` | `UObject` | Reject bad settings. Checked in editor builds only. |
| `GetGeneratedMapClass() const` | `ULimenMapAlgorithm` | Pure virtual. Return a concrete `ULimenProceduralMap` subclass. |
| `GenerateMap(Parameters, OutMap)` | `ULimenMapAlgorithm` | Pure virtual, protected. Produce the data. |

`Init`, `Run`, `Stop` and `Exit` are private and `final`.

`ULimenMapAlgorithm` and `ULimenProceduralMap` are `NotBlueprintable`. Write algorithms and map classes in C++.

## Limitations & Edge Cases

* **One request per instance.** Starting another silently cancels the first. Use one algorithm object for each concurrent request.
* **No failure reason.** A failed request reports only `false` or `nullptr`. The module logs nothing.
* **No progress reporting.**
* **Editor and packaged builds differ.** `IsDataValid` is not called outside the editor, so `GenerateMap` should still check its input.
* **The delegate parameter is a non-const reference.** You cannot pass a temporary such as `FAlgorithmFinish::CreateUObject(...)`. Declare a local variable first.

## Related

* [Quick Start: Map Generation](procedural-maps-quickstart-map-generation.md)
* [Module Overview](procedural-maps-overview.md)
* API: [`ULimenMapAlgorithm`](procedural-maps-api-ulimen-map-algorithm.md), [`UProceduralMapParameters`](procedural-maps-api-u-procedural-map-parameters.md), [`ULimenProceduralMap`](procedural-maps-api-ulimen-procedural-map.md)
