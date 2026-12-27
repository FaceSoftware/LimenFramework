# ULimenChromaticAberrationSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenChromaticAberrationSetting.h"` |
 **Inherits** | `ULimenValueSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This value setting controls post-process chromatic-aberration intensity (Unreal's scene-fringe intensity). Its default configuration exposes values from `0.0` to `1.0`, with a default value of `0.5`. It registers with the graphical subsystem's post-process evaluation delegate so the applied value is written to the camera settings.

## Properties

This class declares no public or protected data properties of its own.

## Functions

### `ULimenChromaticAberrationSetting`
```cpp
ULimenChromaticAberrationSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets development name `setting_chromaticaberration`, category `Post Process FX`, display name `Chromatic Aberration`, description `Distortion effect.`, and two displayed decimals.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base implementation, appends `0.f` and `1.f` to `ValueRange`, sets the default to `0.5f`, then registers its post-process callback if an owning graphical subsystem exists.

### `PostProcessSettingEvaluate`
```cpp
void PostProcessSettingEvaluate(FPostProcessSettings& Settings);
```
* **Specifiers:** C++ only; private callback
* **Parameters:** `Settings` — post-process settings being assembled for the camera.
* **Returns:** None.
* **Behavior:** Checks that `GetCurrentValue()` is within the configured range, enables `bOverride_SceneFringeIntensity`, and assigns `GetAppliedValue()` to `SceneFringeIntensity`.

## Lifecycle & Usage Notes

The callback is registered during `SetDefaults` when the subsystem can be resolved. Note that the range check uses the current value while the value written to post-processing is the applied value.

## Related
* [Post-Process Effects](limen-graphic-settings-system-post-process-effects.md)
* [Graphic Settings Subsystem API Reference](limen-graphic-settings-api-ulimen-graphical-settings-subsystem.md)