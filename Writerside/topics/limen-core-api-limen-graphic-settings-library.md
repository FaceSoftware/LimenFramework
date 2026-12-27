# ULimenGraphicSettingsLibrary

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintLibraries/LimenGraphicSettingsLibrary.h"` |
| **Inherits** | `UBlueprintFunctionLibrary` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

This static Blueprint library reads and changes Unreal game-user graphics settings: supported/current/default display resolution, window mode, overall and individual scalability levels, resolution scale, and ray-tracing state. It wraps engine settings and does not persist them automatically; call `ApplyAllSettings` and/or `SaveAllSettings` at the appropriate point in a settings workflow. Data wrappers [`FResolutionData`](limen-core-api-f-resolution-data.md), [`FQualityLevelData`](limen-core-api-f-quality-level-data.md), and [`FWindowModeData`](limen-core-api-f-window-mode-data.md) provide UI-friendly values.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `FullscreenModeData` | `const FWindowModeData` | Fullscreen data | `inline static` | Shared prebuilt wrapper for fullscreen mode. |
| `WindowedModeData` | `const FWindowModeData` | Windowed data | `inline static` | Shared prebuilt wrapper for windowed mode. |
| `WindowedFullscreenModeData` | `const FWindowModeData` | Borderless/windowed fullscreen data | `inline static` | Shared prebuilt wrapper for windowed fullscreen mode. |

## Functions

### `GetSupportedResolutions`
```cpp
static TArray<FResolutionData> GetSupportedResolutions();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Supported fullscreen resolutions as data wrappers; empty array if the engine query fails.
* **Behavior:** Queries `UKismetSystemLibrary::GetSupportedFullscreenResolutions` and wraps each returned `FIntPoint`.

### `GetCurrentResolution`
```cpp
static FResolutionData GetCurrentResolution();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Last-confirmed screen resolution from `UGameUserSettings`.
* **Behavior:** Requires `GEngine` and game-user settings (checked), then wraps the resolution.

### `GetDefaultResolution`
```cpp
static FResolutionData GetDefaultResolution();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Default screen resolution from game-user settings.
* **Behavior:** Requires valid engine settings and wraps the default size.

### `SetResolution`
```cpp
static void SetResolution(const FString& InResolution);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `InResolution` must be a `WxH` string accepted by `FResolutionData` (lowercase `x`).
* **Returns:** None.
* **Behavior:** Parses the string and sets `UGameUserSettings::SetScreenResolution`; it does not apply or save settings.

### `GetAllWindowModes`
```cpp
static TArray<FWindowModeData> GetAllWindowModes();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Three wrappers in Fullscreen, Windowed Fullscreen, Windowed order.
* **Behavior:** Constructs the choices directly; it does not query platform-specific mode availability.

### `GetFullscreenModeData`
```cpp
static const FWindowModeData& GetFullscreenModeData();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Const reference to the shared fullscreen wrapper.
* **Behavior:** Returns `FullscreenModeData` without allocating a new wrapper.

### `GetWindowedModeData`
```cpp
static const FWindowModeData& GetWindowedModeData();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Const reference to the shared windowed wrapper.
* **Behavior:** Returns `WindowedModeData`.

### `GetWindowedFullscreenModeData`
```cpp
static const FWindowModeData& GetWindowedFullscreenModeData();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Const reference to the shared windowed-fullscreen wrapper.
* **Behavior:** Returns `WindowedFullscreenModeData`.

### `GetCurrentWindowMode`
```cpp
static FWindowModeData GetCurrentWindowMode();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Current fullscreen mode wrapped with its display label.
* **Behavior:** Reads `UGameUserSettings::GetFullscreenMode`; engine/settings pointers are checked.

### `SetWindowMode`
```cpp
static void SetWindowMode(const FString& InWindowMode);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Exact display string `Fullscreen`, `Windowed Fullscreen`, or `Windowed`.
* **Returns:** None.
* **Behavior:** Constructs `FWindowModeData` and passes its enum to `SetFullscreenMode`. The wrapper does not report unknown strings; use only the labels returned by this library. This call alone does not apply/save.

### `GetAllQualityLevels`
```cpp
static TArray<FQualityLevelData> GetAllQualityLevels();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Low, Medium, High, Epic, Cinematic, and Custom data wrappers.
* **Behavior:** Builds this fixed list, independent of current hardware.

### `GetOverallQualityLevel`
```cpp
static FQualityLevelData GetOverallQualityLevel();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Current overall scalability level.
* **Behavior:** Reads `GetOverallScalabilityLevel` and wraps it; engine/settings pointers are checked.

### `SetOverallQualityLevel`
```cpp
static void SetOverallQualityLevel(const FString& InQualityLevel);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Exact quality display string recognized by `FQualityLevelData`.
* **Returns:** None.
* **Behavior:** Parses the string and applies its engine integer only when it matches one of the returned supported levels. Unknown input is silently ignored; it does not call apply/save.

### `GetResolutionScale`
```cpp
static void GetResolutionScale(float& CurrentScaleNormalized, float& CurrentScaleValue,
    float& MinScaleValue, float& MaxScaleValue);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Four output references populated by `GetResolutionScaleInformationEx`.
* **Returns:** None.
* **Behavior:** Forwards outputs from game-user settings; engine and settings pointers are checked.

### `SetResolutionScale`
```cpp
static void SetResolutionScale(const float InResolutionQuality);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** New resolution-quality/screen-percentage value, passed through to Unreal.
* **Returns:** None.
* **Behavior:** Calls `SetResolutionScaleValueEx`; no additional clamp, apply, or save is performed here.

### Individual quality getters and setters

Each pair below reads or writes the corresponding `UGameUserSettings` scalability field. Getters return `FQualityLevelData`; setters pass `GetUEQualityLevel()` to the engine. All check `GEngine` and the user-settings pointer. They only stage the setting; use `ApplyAllSettings` to apply and `SaveAllSettings` to persist.

#### `GetViewDistanceQuality` / `SetViewDistanceQuality`
```cpp
static FQualityLevelData GetViewDistanceQuality();
static void SetViewDistanceQuality(const FQualityLevelData& InViewDistanceQuality);
```
Reads/writes view-distance quality.

#### `GetAntiAliasingQuality` / `SetAntiAliasingQuality`
```cpp
static FQualityLevelData GetAntiAliasingQuality();
static void SetAntiAliasingQuality(const FQualityLevelData& InAntiAliasingQuality);
```
Reads/writes anti-aliasing quality.

#### `GetShadowQuality` / `SetShadowQuality`
```cpp
static FQualityLevelData GetShadowQuality();
static void SetShadowQuality(const FQualityLevelData& InQuality);
```
Reads/writes shadow quality.

#### `GetGlobalIlluminationQuality` / `SetGlobalIlluminationQuality`
```cpp
FQualityLevelData GetGlobalIlluminationQuality();
static void SetGlobalIlluminationQuality(const FQualityLevelData& InQuality);
```
Reads/writes global-illumination quality. The getter is declared as a non-static member in the header, unlike the other library functions; preserve that declaration when calling it from C++.

#### `GetReflectionQuality` / `SetReflectionQuality`
```cpp
static FQualityLevelData GetReflectionQuality();
static void SetReflectionQuality(const FQualityLevelData& InQuality);
```
Reads/writes reflection quality.

#### `GetPostProcessQuality` / `SetPostProcessQuality`
```cpp
static FQualityLevelData GetPostProcessQuality();
static void SetPostProcessQuality(const FQualityLevelData& InQuality);
```
Reads/writes post-processing quality.

#### `GetTextureQuality` / `SetTextureQuality`
```cpp
static FQualityLevelData GetTextureQuality();
static void SetTextureQuality(const FQualityLevelData& InQuality);
```
Reads/writes texture quality.

#### `GetVisualEffectsQuality` / `SetVisualEffectsQuality`
```cpp
static FQualityLevelData GetVisualEffectsQuality();
static void SetVisualEffectsQuality(const FQualityLevelData& InQuality);
```
Reads/writes visual-effects quality.

#### `GetFoliageQuality` / `SetFoliageQuality`
```cpp
static FQualityLevelData GetFoliageQuality();
static void SetFoliageQuality(const FQualityLevelData& InQuality);
```
Reads/writes foliage quality.

#### `GetShadingQuality` / `SetShadingQuality`
```cpp
static FQualityLevelData GetShadingQuality();
static void SetShadingQuality(const FQualityLevelData& InQuality);
```
Reads/writes shading quality.

### `ApplyAllSettings`
```cpp
static void ApplyAllSettings();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls `ApplySettings(false)` and then `ApplyResolutionSettings(false)` on the game-user settings.

### `SaveAllSettings`
```cpp
static void SaveAllSettings();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls `SaveSettings()` to persist the current settings.

### `EnableRayTracing`
```cpp
static void EnableRayTracing(const bool bEnable);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `bEnable` is the requested console-variable boolean.
* **Returns:** None.
* **Behavior:** Finds `r.RayTracing`, checks that the variable exists, and sets it. This directly changes the console variable; it does not check hardware support first.

### `IsRayTracingEnabled`
```cpp
static bool IsRayTracingEnabled();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Current `r.RayTracing` value.
* **Behavior:** Reads the console variable after checking it exists.

### `IsRaytracingSupported`
```cpp
static bool IsRaytracingSupported();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** `GRHISupportsRayTracing` for the active RHI.
* **Behavior:** Reports engine/RHI support; it does not query whether the console variable is enabled.

## Lifecycle & Usage Notes

No lifecycle state is owned by this static function library. Methods accessing `GEngine` or settings use `check`, so they expect the game-user-settings service to be available. Resolution/window/quality setters stage values; apply and save explicitly. Ray tracing uses the `r.RayTracing` console variable and hardware support should be checked separately.

## Related
* [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
* [Quick Start](limen-core-quickstart-graphics-and-pso.md)
* [`FResolutionData`](limen-core-api-f-resolution-data.md)
* [`FQualityLevelData`](limen-core-api-f-quality-level-data.md)
* [`FWindowModeData`](limen-core-api-f-window-mode-data.md)