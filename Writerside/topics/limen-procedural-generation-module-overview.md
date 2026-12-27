# LimenProceduralGeneration Module

`LimenProceduralGeneration` is a runtime module in the `LimenProceduralGeneration` plugin and loads in the `Default` phase. It is currently a module scaffold: it registers `FLimenProceduralGenerationModule` with Unreal's module manager, and both lifecycle hooks are empty. It contains no generation algorithms, actors, components, subsystems, data assets, delegates, or reflected types.

The plugin descriptor marks the plugin as both beta and experimental (`IsBetaVersion` and `IsExperimentalVersion` are `true`).

## Dependencies

| Visibility | Modules |
| :--- | :--- |
| Public | `Core` |
| Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `LimenCore` |

To include the module's public header, add the module to your own `.Build.cs`:

```csharp
PrivateDependencyModuleNames.AddRange(new string[] { "LimenProceduralGeneration" });
```

Private dependencies are not re-exported. The public header needs only `Core`. Add any other modules that your own code uses directly to that module's build rules.

At plugin level, the descriptor requires the [LimenCore](limen-core-overview.md) plugin. The descriptor also declares other modules besides this one. `LimenProceduralGeneration.Build.cs` depends on none of them, so adding this module to your build rules does not make their types available to your code.

## Module Startup

`FLimenProceduralGenerationModule::StartupModule()` and `FLimenProceduralGenerationModule::ShutdownModule()` are empty. Loading the module starts no service and requires no project settings.

## Systems

| System | What it covers | Quick Start |
| :--- | :--- | :--- |
| [Module Lifecycle](limen-procedural-generation-system-module-lifecycle.md) | Module registration, loading, and the empty startup and shutdown hooks. | [Quick Start](limen-procedural-generation-quickstart-module-lifecycle.md) |

## Public Types

| Type | Header | Role |
| :--- | :--- | :--- |
| [`FLimenProceduralGenerationModule`](limen-procedural-generation-api-flimen-procedural-generation-module.md) | `LimenProceduralGeneration.h` | `IModuleInterface` implementation for this module. |
