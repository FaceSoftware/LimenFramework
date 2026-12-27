# ProceduralMaps Module

`ProceduralMaps` is a runtime module in the `LimenProceduralGeneration` plugin and loads in the `Default` phase. It provides a C++ framework for procedural maps: it generates map data on a worker thread, turns that data into world content through methods you implement, and reports when players enter or complete a map.

The module ships no generator and no content. You supply the parameters class, the algorithm, the map data class and the builder. The plugin descriptor marks the plugin as beta and experimental.

## Dependencies

| Visibility | Modules |
| :--- | :--- |
| Public | `Core`, `CoreUObject`, `Engine`, `GameplayTags`, `LimenCore`, `LimenLevelTransitions`, `LimenSaveSystem` |
| Private | `Slate`, `SlateCore`, `NavigationSystem`, `LimenGlobalRandomStream`, `LimenProceduralGeneration`, `ProceduralMesh` |

The modules whose types appear in the public headers are public dependencies. Add `ProceduralMaps` and the modules your own code uses directly:

```csharp
PublicDependencyModuleNames.AddRange(new string[]
{
    "Core", "CoreUObject", "Engine", "ProceduralMaps"
});
```

The non-test sources include no header from `LimenLevelTransitions`, `LimenSaveSystem`, `NavigationSystem`, `LimenGlobalRandomStream`, `LimenProceduralGeneration` or `ProceduralMesh`. Only the tests use `ProceduralMesh`. In particular, the module does not save maps and does not provide a random stream to your algorithm.

The plugin descriptor declares only `LimenCore` as a plugin dependency.

<!-- TODO: verify which plugins provide LimenLevelTransitions, LimenSaveSystem and LimenGlobalRandomStream; LimenProceduralGeneration.uplugin lists only LimenCore -->

## Module Startup

`FProceduralMapsModule::StartupModule()` and `ShutdownModule()` are empty. The module creates no subsystem and registers no console command. Nothing runs until your code creates a builder actor or an algorithm.

The header `ProceduralMaps.h` declares and defines the log category `LogLimenProceduralGeneration`. No source file in this module writes to it, so the module logs nothing about failures.

## Systems

| System | What it covers | Quick Start |
| :--- | :--- | :--- |
| [Map Generation](procedural-maps-system-map-generation.md) | Parameters asset, threaded generation algorithm, generated map data, and cancellation. | [Quick Start](procedural-maps-quickstart-map-generation.md) |
| [Map Lifecycle](procedural-maps-system-map-lifecycle.md) | The builder actor: map collections, load, build, destroy, unload, and lifecycle delegates. | [Quick Start](procedural-maps-quickstart-map-lifecycle.md) |
| [Map Manager](procedural-maps-system-map-manager.md) | The per-map actor that reports when a map is entered or completed. | [Quick Start](procedural-maps-quickstart-map-manager.md) |

Read them in this order. Each quick start builds on the classes from the one before it.

## Public Types

| System | Type | Header |
| :--- | :--- | :--- |
| Map Generation | [`UProceduralMapParameters`](procedural-maps-api-u-procedural-map-parameters.md) | `DataAssets/ProceduralMapParameters.h` |
| Map Generation | [`ULimenMapAlgorithm`](procedural-maps-api-ulimen-map-algorithm.md) | `MapBuildAlgorithms/LimenMapAlgorithm.h` |
| Map Generation | [`ULimenProceduralMap`](procedural-maps-api-ulimen-procedural-map.md) | `Maps/LimenProceduralMap.h` |
| Map Lifecycle | [`ALimenProceduralMapBuilder`](procedural-maps-api-alimen-procedural-map-builder.md) | `MapBuilders/LimenProceduralMapBuilder.h` |
| Map Lifecycle | [`FProceduralMapGroup`](procedural-maps-api-fprocedural-map-group.md) | `MapBuilders/LimenProceduralMapBuilder.h` |
| Map Manager | [`ALimenProceduralMapManager`](procedural-maps-api-alimen-procedural-map-manager.md) | `Managers/LimenProceduralMapManager.h` |
| Module | [`FProceduralMapsModule`](procedural-maps-api-fprocedural-maps-module.md) | `ProceduralMaps.h` |

## Behavior to Know

Read these before using the module. Each system page has the details.

* A load can fail before or after `LoadMap` returns. Subscribe to `GetOnMapLoadFailed()` before you call it.
* Failed builds and destroys raise no delegate.
* `EndPlay` does not call `StartDestroyingMap`, so your builder must remove its own content.
* The builder offers no way to cancel a pending load.
* Cancelling or destroying an active algorithm blocks the game thread until `GenerateMap` returns.
* Destroying the builder or changing its collections from an `OnMapBeginLoad` listener can assert.
* Nothing is replicated or saved.

## Automation Tests

The tests in `Private/Tests` compile only with `WITH_DEV_AUTOMATION_TESTS`. `LimenAutomationTestCompat.h` supplies `EAutomationTestFlags_ApplicationContextMask` on engine versions older than 5.5.

| Test group | What it checks |
| :--- | :--- |
| `Limen.ProceduralGeneration.Algorithm.*` | Callback ownership, superseded requests, cancellation, destruction, parameter lifetime, determinism, and invalid requests. |
| `Limen.ProceduralGeneration.Maps.*` | Collections, lifecycle transitions and event order, load failures, failed and stale callbacks, re-entrant calls, manager notifications, `EndPlay` followed by `BeginPlay`, and full runs that spawn transient actors. |
| `LimenPerformance.ProceduralGeneration.*` | Timing and memory measurements with no pass or fail budget. |
| `LimenStress.ProceduralGeneration.*` | Repeated generate, cancel, and teardown cycles. |
