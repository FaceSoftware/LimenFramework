# FUserBrightnessData

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenBrightnessSetting.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FUserBrightnessData` is the value payload used by `ULimenBrightnessSetting` to represent high-tone and low-tone color-gain multipliers. Each tone has a current value and a separate range field intended to describe its limits. The setting uses this payload for its selected, default, and applied data and persists the applied payload.

This is a value type, not a setting object: it does not validate or apply values by itself. Use the setting's value interface to read, change, and apply it.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `HighToneValue` | `float` | `1.f` | `BlueprintReadWrite, SaveGame` | High-tone gain multiplier copied into `FPostProcessSettings::ColorGainHighlights.W` by the brightness setting. |
| `HighToneLimits` | `FVector2D` | `(0.5f, 2.f)` | `BlueprintReadOnly` | Minimum and maximum high-tone multipliers. `ULimenBrightnessSetting` validates against the limits in its `DefaultValue`, not the limits on a proposed value's `HighToneLimits` field. |
| `LowToneValue` | `float` | `1.f` | `BlueprintReadWrite, SaveGame` | Low-tone gain multiplier copied into `FPostProcessSettings::ColorGainShadows.W`. |
| `LowToneLimits` | `FVector2D` | `(0.f, 1.5f)` | `BlueprintReadOnly` | Minimum and maximum low-tone multipliers. `ULimenBrightnessSetting` validates against the limits in its `DefaultValue`, not the limits on a proposed value's `LowToneLimits` field. |

## Functions

### `FUserBrightnessData`
```cpp
FUserBrightnessData() = default;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Uses the in-class field initializers for both tone values and their limit vectors.

## Lifecycle & Usage Notes

The generated default constructor leaves the in-class field initializers in effect. The setting validates proposed tone values against the limit vectors held by its own `DefaultValue` property; the limit vectors inside a proposed payload are not consulted.

## Related
* [Post-Process Effects](limen-graphic-settings-system-post-process-effects.md)
* [Brightness Setting API Reference](limen-graphic-settings-api-ulimen-brightness-setting.md)