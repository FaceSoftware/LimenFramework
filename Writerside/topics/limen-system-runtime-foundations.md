# Runtime Foundations

| | |
| :--- | :--- |
| **Module** | `Limen` |
| **Entry Point** | `ULimenGameInstance` (game-instance access); `FLimenModule` (module load/unload) |
| **Dependencies** | `Limen` (`Core`, `CoreUObject`, `Engine`, `RenderCore` public; `Slate`, `SlateCore`, `EnhancedInput`, `UMG`, `DeveloperSettings`, `LimenCore`, `LimenObjectives`, `LimenInteraction`, `LimenProceduralGeneration`, `LimenTools`, `LimenLevels`, `LimenLevelTransitions` private) |

## Overview & Problem Solved

This module provides the Limen game-instance base type and a typed way to retrieve a world's configured game instance without requiring each caller to repeat validity checks and casts. Use the helper when code already has a `UWorld` and needs either the `ULimenGameInstance` base or another `UGameInstance`-derived type. It is a stateless static lookup rather than a subsystem or service manager: it does not create a game instance, choose the class in project settings, retain the result, or own world-specific gameplay state. Unreal's game-instance selection and lifetime remain external to this helper.

`FLimenModule` is the Unreal module entry point, but its startup and shutdown implementations are empty. There is no module-owned registry, subsystem, delegate, or additional initialization path in the current implementation.

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ULimenGameInstance`](limen-api-ulimen-game-instance.md) | `UGameInstance` base with a templated typed lookup and a Limen-specific convenience overload. |
| [`FLimenModule`](limen-api-flimen-module.md) | Unreal module interface implementation; provides empty startup and shutdown hooks. |

The lookup is a static operation on the supplied world. It holds no cached pointer, does not store or mutate state, and uses Unreal's object validity and cast operations to return the requested type or `nullptr`.

The system declares no Gameplay Tags, Data Assets, developer settings, delegates, or interfaces, and reads no INI values of its own.

### Ownership

| Object | Owner | What this module does with it |
| :--- | :--- | :--- |
| `FLimenModule` | Unreal's module manager | Implements empty load and unload hooks. |
| `ULimenGameInstance` (or subclass) | The engine | Provides the base class. It adds no members and overrides no lifecycle functions. |
| `UWorld` passed to the lookup | The engine or the caller that created it | Reads its Game Instance; keeps no reference. |

### Source Layout and Dependency Usage

| File | Content |
| :--- | :--- |
| `Public/GameInstances/LimenGameInstance.h` | Class declaration and the inline template lookup. |
| `Private/GameInstances/LimenGameInstance.cpp` | Non-template overload, which forwards to the template. |
| `Public/Limen.h`, `Private/Limen.cpp` | Module interface and `IMPLEMENT_MODULE` registration. |
| `Private/Tests/LimenGameInstanceTests.cpp` | Automation test for the lookup, compiled only with `WITH_DEV_AUTOMATION_TESTS`. |

`CoreUObject` and `Engine` are public dependencies, which matches the public header's use of `UGameInstance` and `UWorld`. `Limen.Build.cs` also lists more dependencies than the current sources use:

* `RenderCore` is public. The public header includes `ShaderPipelineCache.h`, although its declarations use nothing from that include.
* `LimenGameInstance.cpp` includes `BlueprintLibraries/LimenCoreStatics.h` in non-shipping builds only, and calls nothing from it.
* The module's sources use no types from `Slate`, `SlateCore`, `EnhancedInput`, `UMG`, `DeveloperSettings`, `LimenObjectives`, `LimenInteraction`, `LimenProceduralGeneration`, `LimenTools`, `LimenLevels`, or `LimenLevelTransitions`.

<!-- TODO: verify which plugins provide LimenObjectives, LimenTools, LimenLevels and LimenLevelTransitions; Limen.uplugin does not list a plugin with any of these names. lf.tree groups LimenObjectives, LimenLevels and LimenLevelTransitions under LimenCore, and LimenTools under LimenInteraction -->

## Lifecycle & Data Flow

1. **Initialization:** Unreal loads the `Limen` runtime module in the descriptor's `Default` phase and calls `FLimenModule::StartupModule()`. That function has no implementation work. Separately, Unreal creates the configured Game Instance class; `ULimenGameInstance` does not override `Initialize()` or other lifecycle callbacks.
2. **Runtime Execution:** A caller passes a `UWorld*` to `ULimenGameInstance::GetGameInstance`. The non-template overload, implemented in `LimenGameInstance.cpp`, forwards to `GetGameInstance<ULimenGameInstance>`. The template then:
    1. Returns `nullptr` if `IsValid(World)` is false.
    2. Calls `World->GetGameInstance()` and applies `Cast<GameInstanceClass>`.
    3. Returns the cast pointer if `IsValid` accepts it, otherwise `nullptr`.
3. **Teardown:** The module's `ShutdownModule()` is empty. The helper owns no reference or resource to release; the engine controls the `UWorld` and `UGameInstance` lifetimes.

No delegates fire, nothing is logged, and no state changes at any step. A caller cannot tell from the `nullptr` result which of the checks failed.

## Decoupling & Extension Points

* The templated overload accepts any type derived from `UGameInstance`, including classes that do not derive from `ULimenGameInstance`; its `static_assert` rejects unrelated types at compile time. The call site depends on an existing `UWorld` rather than a global singleton or a concrete world owner.
* Projects can configure `ULimenGameInstance` or a subclass as their Game Instance class. The helper can then return that subclass by requesting it as the template argument.
* Neither lookup method is a `UFUNCTION`, and the class declares no Blueprint event or delegate. `FLimenModule` has no customization hook beyond Unreal's module interface overrides.

## Limitations & Edge Cases

* An invalid or null world, a world without a Game Instance, or an instance that is not of the requested type returns `nullptr`.
* The module does not set the Game Instance class. If the project uses another class, the Limen-specific overload returns `nullptr` even though the world has a valid Game Instance; use the template with the actual class when appropriate.
* The lookup accesses `UWorld` and `UObject` state directly and has no synchronization or thread checks. Use it on the game thread, consistent with normal Unreal object access.
* The result is not cached or retained. Callers must respect the lifetime of the returned engine-owned object.
* Calling the non-template form through a subclass name, such as `UMyGameInstance::GetGameInstance(World)`, still returns `ULimenGameInstance*`. Request the subclass with `GetGameInstance<UMyGameInstance>(World)`.
* Neither lookup is replicated or network-aware. Each process resolves only its own Game Instance.
* The automation test uses `EAutomationTestFlags_ApplicationContextMask`, a symbol introduced in Unreal Engine 5.5. It does not compile on 5.3, the version named in `Limen.uplugin`.

<!-- BUG: LimenGameInstanceTests.cpp uses EAutomationTestFlags_ApplicationContextMask (UE 5.5+), which does not compile on the UE 5.3 named in Limen.uplugin -->
<!-- TODO: verify which engine version the project actually builds with -->

## Related

* [Quick Start: Runtime Foundations](limen-quickstart-runtime-foundations.md)
* [Module Overview](limen-module-overview.md)