# Module Lifecycle

| | |
| :--- | :--- |
| **Module** | `LimenProceduralGeneration` |
| **Entry Point** | `FLimenProceduralGenerationModule` (module load/unload) |
| **Dependencies** | `Core` public; `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `LimenCore` private |

## Overview & Problem Solved

This system makes `LimenProceduralGeneration` a loadable Unreal module. Unreal needs a registered `IModuleInterface` implementation for each C++ module, and this one supplies it.

It is the only system in the module. Despite the module's name, the current sources implement no procedural generation: there is no generator, seed or random-stream handling, spawning, mesh or map construction, or generation request API. Do not add a dependency on this module expecting generation behavior.

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| `FLimenProceduralGenerationModule` | Derives from `IModuleInterface` and overrides `StartupModule()` and `ShutdownModule()` with empty implementations. |

`IMPLEMENT_MODULE(FLimenProceduralGenerationModule, LimenProceduralGeneration)` in `LimenProceduralGeneration.cpp` registers the class under the module name `LimenProceduralGeneration`. That name is what you pass to `FModuleManager`.

The class holds no member variables and declares no methods beyond the two overrides. All other `IModuleInterface` behavior is inherited from the engine. The module declares no `UCLASS`, `USTRUCT`, `UENUM`, or `UINTERFACE` types, so nothing in it is visible to Blueprint. It also declares no Gameplay Tags, Data Assets, developer settings, delegates, console commands, or log categories, and reads no INI values.

### Ownership

| Object | Owner | What this module does with it |
| :--- | :--- | :--- |
| `FLimenProceduralGenerationModule` | Unreal's module manager | Implements empty load and unload hooks. |

The module creates and retains no other objects.

### Source Layout and Dependency Usage

| File | Content |
| :--- | :--- |
| `LimenProceduralGeneration.Build.cs` | Build rules; uses `PCHUsageMode.UseExplicitOrSharedPCHs`. |
| `Public/LimenProceduralGeneration.h` | Module class declaration. |
| `Private/LimenProceduralGeneration.cpp` | Empty lifecycle hooks and `IMPLEMENT_MODULE` registration. |

`LimenProceduralGeneration.Build.cs` lists more dependencies than the current sources use. The header includes only `CoreMinimal.h` and `Modules/ModuleManager.h`, and the implementation file includes only the module header. No types from `CoreUObject`, `Engine`, `Slate`, `SlateCore`, or `LimenCore` are used.

The implementation file defines and undefines `LOCTEXT_NAMESPACE`, but declares no localized text.

## Lifecycle & Data Flow

1. **Initialization:** Unreal loads this `Runtime` module in the descriptor's `Default` loading phase and calls `FLimenProceduralGenerationModule::StartupModule()`. The function performs no work.
2. **Runtime Execution:** There is none. The module does not tick, bind to engine or world delegates, accept requests, or hold state.
3. **Teardown:** When the module is unloaded, including at engine shutdown or before a dynamic reload, Unreal can call `ShutdownModule()`. The function is empty because there is nothing to release.

No delegates fire and nothing is logged at any step.

## Decoupling & Extension Points

* The module exposes no interfaces, virtual hooks of its own, `BlueprintNativeEvent` functions, or Gameplay Tags for extension.
* `FLimenProceduralGenerationModule` is not an extension point. It is declared without the `LIMENPROCEDURALGENERATION_API` export macro, and Unreal creates the registered instance itself. Deriving from the class does not replace that instance.
* The module depends on no sibling module of its plugin.

## Limitations & Edge Cases

* The module provides no procedural generation functionality.
* The class is not exported. Consumers can obtain the loaded instance through the `FModuleManager` templates, but should not construct the class or call its methods non-virtually from another module.
* `StartupModule()` and `ShutdownModule()` are invoked by the module manager. Game code has no reason to call them.
* The code has no threading, replication, or tick-order behavior of its own.
* The plugin descriptor marks the plugin as beta and experimental.

## Related

* [Quick Start: Module Lifecycle](limen-procedural-generation-quickstart-module-lifecycle.md)
* [Module Overview](limen-procedural-generation-module-overview.md)
