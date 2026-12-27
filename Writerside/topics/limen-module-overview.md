# Limen Module

`Limen` is a runtime module in the [Limen](limen-overview.md) plugin and loads in the `Default` phase. Its current public runtime foundation is a `UGameInstance` subtype and typed, null-safe helpers for resolving it from a `UWorld`; the lookup is a static helper, not a subsystem or manager, and the module startup hooks do not register additional services.

## Dependencies

| Visibility | Modules |
| :--- | :--- |
| Public | `Core`, `CoreUObject`, `Engine`, `RenderCore` |
| Private | `Slate`, `SlateCore`, `EnhancedInput`, `UMG`, `DeveloperSettings`, `LimenCore`, `LimenObjectives`, `LimenInteraction`, `LimenProceduralGeneration`, `LimenTools`, `LimenLevels`, `LimenLevelTransitions` |

Add the module to your own `.Build.cs`:

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "Limen", "CoreUObject", "Engine" });
```

Public dependencies are propagated to modules that depend on `Limen`, so the `CoreUObject` and `Engine` types used by `LimenGameInstance.h` are available to consumers. Listing the modules that your own code uses directly, as above, keeps your build rules explicit. Private dependencies are not propagated. Plugin-level requirements declared by the descriptor are listed on the [plugin overview](limen-overview.md); they are distinct from this module's compile-time dependencies.

<!-- TODO: verify which plugins provide LimenObjectives, LimenTools, LimenLevels and LimenLevelTransitions; Limen.uplugin does not list a plugin with any of these names. lf.tree groups LimenObjectives, LimenLevels and LimenLevelTransitions under LimenCore, and LimenTools under LimenInteraction -->

## Module Startup

`FLimenModule::StartupModule()` and `FLimenModule::ShutdownModule()` are empty. The descriptor identifies the module as `Runtime` with `LoadingPhase` `Default`; the module does not configure the project's Game Instance class for you.

## Systems

| System | What it covers | Quick Start |
| :--- | :--- | :--- |
| [Runtime Foundations](limen-system-runtime-foundations.md) | Limen module lifecycle and null-safe typed lookup of the configured game instance from a world. | [Quick Start](limen-quickstart-runtime-foundations.md) |

## API Reference

| Type | Reference |
| :--- | :--- |
| `ULimenGameInstance` | [Limen game instance and typed world lookup](limen-api-ulimen-game-instance.md) |
| `FLimenModule` | [Module lifecycle implementation](limen-api-flimen-module.md) |