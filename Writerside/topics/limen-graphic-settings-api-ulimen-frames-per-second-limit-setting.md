# ULimenFramesPerSecondLimitSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenFramesPerSecondLimitSetting.h"` |
 **Inherits** | `ULimenValueSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This scalar setting applies a maximum frame-rate limit through `UGameUserSettings`. It floors the selected value, treats values below the range's lower bound as unlimited, clamps the other values to its configured range, and applies the engine settings after updating the limit.

The default configuration presents the range from 0 to 360, with a special unlimited interval below the default lower bound of 30 and a default selected value of 60. The range itself is editable.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `FPSRange` | `FFloatRange` | Inclusive 30–360 | `EditAnywhere, Category="FPS Limit Setting"` | Configurable bounded range used for clamping. Missing bounds are restored to inclusive 30 and 360 in `SetDefaults`. |

## Functions

### `ULimenFramesPerSecondLimitSetting`
```cpp
ULimenFramesPerSecondLimitSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets category `Display`, display name `FPS Limit`, the limit description, zero displayed decimals, and an inclusive `FPSRange` of 30 to 360.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base implementation. If the range is degenerate, replaces it with inclusive 30–360; otherwise fills in either missing bound with the corresponding default. Appends `0.f` and the upper bound to `ValueRange`, and sets `DefaultSettingValue=60.f`.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(const bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — apply origin; unused.
* **Returns:** None.
* **Behavior:** Floors `GetCurrentValue()`. If the floored value is below `FPSRange`'s lower bound, maps it to `0.f` (unlimited); otherwise clamps it to `FPSRange`. It then sets that limit on `GEngine->GetGameUserSettings()` and calls `ApplySettings(false)`.

## Lifecycle & Usage Notes

`SetDefaults` appends `0.f` and the configured FPS upper bound to the inherited `ValueRange` and sets the default to 60. The unlimited special case is a strict comparison: a floored value below the configured lower bound becomes `0.f`, while a value exactly equal to that lower bound is applied as the lower bound. `ApplySettingImplementation` dereferences `GEngine` and its game-user-settings object without a null check, so application requires both to be available.

## Related
* [Display Settings](limen-graphic-settings-system-display-settings.md)
* [Module Overview](limen-graphic-settings-overview.md)