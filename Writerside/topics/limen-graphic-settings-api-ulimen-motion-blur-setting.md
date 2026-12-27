# ULimenMotionBlurSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenMotionBlurSetting.h"` |
 **Inherits** | `ULimenValueSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This value setting controls the active camera's post-process motion-blur amount. It is a scalar with an implementation-defined range of `0.0` to `1.0`, initialized with a default of `0.5`. During default setup it registers a callback with `ULimenGraphicalSettingsSubsystem`; each post-process evaluation reads the applied value and enables the motion-blur override.

## Properties

This class declares no public or protected data properties of its own.

## Functions

### `ULimenMotionBlurSetting`
```cpp
ULimenMotionBlurSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets development name `setting_motionblur`, category `Post Process FX`, display name `Motion Blur`, description, and one displayed decimal place.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base implementation, appends the range endpoints `0.f` and `1.f`, sets the default to `0.5f`, then registers `PostProcessSettingsEvaluate` on the owner graphical subsystem's evaluation delegate when that subsystem exists.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(const bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — user-request flag; unused.
* **Returns:** None.
* **Behavior:** Empty; the applied value is consumed in the post-process callback.

### `PostProcessSettingsEvaluate`
```cpp
void PostProcessSettingsEvaluate(FPostProcessSettings& Settings);
```
* **Specifiers:** C++ only; private callback
* **Parameters:** `Settings` — settings being assembled for camera post-processing.
* **Returns:** None.
* **Behavior:** Reads `GetAppliedValue()`, checks it is within `ValueRange[0]` and `ValueRange[1]`, enables `bOverride_MotionBlurAmount`, and assigns `MotionBlurAmount`.

## Lifecycle & Usage Notes

The setting's range is appended in `SetDefaults`; its callback is registered with a UObject-bound delegate only when the owner graphical subsystem is available. The implementation uses the applied value and relies on the range array containing both endpoints when the callback fires.

## Related
* [Post-Process Effects](limen-graphic-settings-system-post-process-effects.md)
* [Graphic Settings Subsystem API Reference](limen-graphic-settings-api-ulimen-graphical-settings-subsystem.md)