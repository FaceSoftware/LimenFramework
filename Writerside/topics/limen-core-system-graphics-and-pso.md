# Graphics Settings and PSO Batching

 | |
 :--- | :--- |
 **Module** | `LimenCore` |
 **Entry Point** | `ULimenGraphicSettingsLibrary`, `FLimenPSOCompiler` |
 **Dependencies** | `LimenCore`, `Core`, `CoreUObject`, `Engine` (the module itself uses `RHI` and `RenderCore`) |

## Overview & Problem Solved

Two independent helpers cover what a game's video options and loading flow usually need:

* **`ULimenGraphicSettingsLibrary`** wraps `UGameUserSettings` for resolution, window mode, scalability levels and resolution scale, and pairs engine values with display strings so an options menu can round-trip the text it shows. It also reads and writes the `r.RayTracing` console variable.
* **`FLimenPSOCompiler`** switches the engine's bundled pipeline state object (PSO) cache precompilation (`FShaderPipelineCache`) between loading screen, UI and gameplay behavior.

Use `UGameUserSettings` directly when you need anything not wrapped here, such as frame rate limit, VSync, benchmarking or video mode confirmation. `FLimenPSOCompiler` does not control the engine's runtime PSO precaching system.

## Architecture & Key Components

Neither part owns state of its own. The library is a set of functions over `GEngine->GetGameUserSettings()`; the compiler is a function-local static singleton over the engine's static `FShaderPipelineCache` API. The two do not call each other.

 Type | Role |
 :--- | :--- |
 `ULimenGraphicSettingsLibrary` | Blueprint function library for graphics options. Exported. |
 `FResolutionData` | `FIntPoint` plus its `WxH` text. |
 `FQualityLevelData` | `EQualityLevel` plus its display text. |
 `FWindowModeData` | `EWindowMode::Type` plus its display text. |
 `EQualityLevel` | `Undefined` (-2), `Custom` (-1), `Low` (0), `Medium` (1), `High` (2), `Epic` (3), `Cinematic` (4), hidden `MAX`. Unscoped enum. |
 `LimenSettings::QualityLevels`, `LimenSettings::WindowModes` | The display strings, created with `FText::FromString` (not localized). |
 `FLimenPSOCompiler` | Plain C++ singleton with `EContext` `LoadingScreen`, `UI`, `InGame`. Exported, not visible to Blueprint. |

The three data structs have no `LIMENCORE_API` macro. Their constructors and accessors are inline and can be used from other modules.

<!-- TODO: verify that declaring UPROPERTYs of FResolutionData, FQualityLevelData or FWindowModeData in another module links, since these USTRUCTs are not exported -->

### Data structs

 Struct | Construction | On bad input |
 :--- | :--- | :--- |
 `FResolutionData` | From `FIntPoint`, or from a `WxH` string with a lowercase `x`. | `check` fails |
 `FQualityLevelData` | From `int32` (-1 to 4) or `EQualityLevel`. | `checkNoEntry` |
 `FQualityLevelData` | From a display string (case-insensitive). | Level stays `Undefined`, text stays empty |
 `FWindowModeData` | From `EWindowMode::Type`. | `checkNoEntry` |
 `FWindowModeData` | From `Fullscreen`, `Windowed Fullscreen` or `Windowed` (case-insensitive). | Mode stays at value 0, which is **Fullscreen**; text stays empty |

C++ accessors are `FResolutionData::GetResolution()`, `FQualityLevelData::GetQualityLevel()` and `GetUEQualityLevel()`, and `FWindowModeData::GetWindowMode()`.

### Library functions

 Function | Behavior |
 :--- | :--- |
 `GetSupportedResolutions()` | From `UKismetSystemLibrary::GetSupportedFullscreenResolutions`; empty array if that fails. |
 `GetCurrentResolution()` | The **last confirmed** screen resolution. |
 `GetDefaultResolution()` | The engine default resolution. |
 `SetResolution(FString)` | Parses `WxH` and calls `SetScreenResolution`. |
 `GetAllWindowModes()` | Fullscreen, windowed fullscreen, windowed. |
 `GetFullscreenModeData()`, `GetWindowedModeData()`, `GetWindowedFullscreenModeData()` | Prebuilt static `FWindowModeData`. |
 `GetCurrentWindowMode()` / `SetWindowMode(FString)` | `GetFullscreenMode` / `SetFullscreenMode`. |
 `GetAllQualityLevels()` | Low, Medium, High, Epic, Cinematic **and Custom**. |
 `GetOverallQualityLevel()` | `GetOverallScalabilityLevel`; `-1` maps to `Custom`. |
 `SetOverallQualityLevel(FString)` | Applies the level if the string is recognized, otherwise does nothing. |
 `GetResolutionScale(...)` / `SetResolutionScale(float)` | `GetResolutionScaleInformationEx` / `SetResolutionScaleValueEx`. |
 `ApplyAllSettings()` | `ApplySettings(false)` then `ApplyResolutionSettings(false)`. |
 `SaveAllSettings()` | `SaveSettings()`. |
 `EnableRayTracing(bool)` / `IsRayTracingEnabled()` | Sets or reads `r.RayTracing`. |
 `IsRaytracingSupported()` | Returns `GRHISupportsRayTracing`. |

Per-group quality functions take or return `FQualityLevelData`:

 Group | Getter / setter |
 :--- | :--- |
 View distance | `GetViewDistanceQuality` / `SetViewDistanceQuality` |
 Anti-aliasing | `GetAntiAliasingQuality` / `SetAntiAliasingQuality` |
 Shadows | `GetShadowQuality` / `SetShadowQuality` |
 Global illumination | `GetGlobalIlluminationQuality` (**not static**) / `SetGlobalIlluminationQuality` |
 Reflections | `GetReflectionQuality` / `SetReflectionQuality` |
 Post process | `GetPostProcessQuality` / `SetPostProcessQuality` |
 Textures | `GetTextureQuality` / `SetTextureQuality` |
 Visual effects | `GetVisualEffectsQuality` / `SetVisualEffectsQuality` |
 Foliage | `GetFoliageQuality` / `SetFoliageQuality` |
 Shading | `GetShadingQuality` / `SetShadingQuality` |

### PSO compiler functions

 Function | Behavior |
 :--- | :--- |
 `FLimenPSOCompiler::Get()` | Returns the singleton pointer; never null. |
 `StartBatching(EContext::LoadingScreen)` | Pause, set batch mode `Fast`, resume. |
 `StartBatching(EContext::UI)` | Pause, set batch mode `Background`, resume. |
 `StartBatching(EContext::InGame)` | Only pauses batching, despite the function name. |
 `StopBatching()` | Pauses batching. |
 `IsBatchingRunning()` | `!FShaderPipelineCache::IsBatchingPaused()`. |

## Lifecycle & Data Flow

1. **Initialization:** Nothing to initialize. The library requires `GEngine` and its game user settings. The singleton is constructed on the first `Get()`.
2. **Runtime Execution:**
   * Setters only change values held by `UGameUserSettings`. Call `ApplyAllSettings()` to make them take effect and `SaveAllSettings()` to persist them.
   * The PSO helper is driven by your game flow: `LoadingScreen` behind loading screens, `UI` in menus, `InGame` when gameplay starts. Nothing in this helper switches context automatically.
3. **Teardown:** None. The singleton has an empty destructor and does not restore the batching state.

## Decoupling & Extension Points

There are no virtual functions or delegates. To add options, write your own function library next to this one and reuse the data structs. To follow level transitions automatically, call `FLimenPSOCompiler` from your own loading or game flow code; see [Gameplay Framework](limen-core-system-gameplay-framework.md).

## Limitations & Edge Cases

<warning>
<code>SetResolution</code> asserts on malformed input, and <code>SetWindowMode</code> silently selects fullscreen for an unrecognized string. Only pass strings obtained from this library or validated by you.
</warning>

* **Game thread:** treat all of these calls as game-thread only. None of them locks or marshals.
* **Asserts:** getters and setters `check(GEngine)` and the user settings object.
* **Resolution parsing:** `1920X1080`, a missing separator or a non-numeric side fails a `check`. In builds where checks are compiled out, malformed input is not handled at all.
* **Current resolution can be stale:** `GetCurrentResolution` reads the last confirmed value while `GetCurrentWindowMode` reads the current setting. The library exposes no confirm function; call `UGameUserSettings::ConfirmVideoMode()` yourself after the player accepts a change.
  <!-- TODO: verify which engine paths update LastConfirmedScreenResolution in the target engine version -->
* **`GetGlobalIlluminationQuality` is a non-const instance function,** unlike every other member. From C++ use `GetMutableDefault<ULimenGraphicSettingsLibrary>()`; in Blueprint it asks for a target.
* **`Custom` as an input:** `GetAllQualityLevels` includes `Custom`, and passing it to a setter forwards `-1` to the engine. Filter it out of selectable options.
  <!-- TODO: verify how the engine treats scalability level -1 in SetOverallScalabilityLevel and the per-group setters (likely clamped to Low) -->
* **Out-of-range levels:** a getter asserts if the settings report a level outside -1 to 4, which custom scalability configurations could produce.
* **Default-constructed `FQualityLevelData`** is `Undefined` (-2). Do not pass it to a setter.
* **Name pollution:** `EQualityLevel` is unscoped, so `Low`, `High`, `Custom`, `MAX` and the rest enter the global namespace.
* **Ray tracing:** `EnableRayTracing` only sets `r.RayTracing`. It does not check hardware support and does not save anything.
  <!-- TODO: verify that changing r.RayTracing at runtime has any effect; in current UE5 it is a read-only project setting that normally requires a restart, and r.RayTracing.Enable is the runtime toggle -->
* **PSO pause nesting:** `StartBatching` calls pause then resume. If the engine counts pauses, an earlier `StopBatching` or `InGame` call would leave batching paused. Confirm with `IsBatchingRunning()`.
  <!-- TODO: verify whether FShaderPipelineCache::PauseBatching and ResumeBatching are reference counted in the target engine version -->
* **PSO cache availability:** batching only matters when the project uses a bundled pipeline cache.

## Related

* [Quick Start: Graphics Settings and PSO Batching](limen-core-quickstart-graphics-and-pso.md)
* [Module Overview](limen-core-module-overview.md)
