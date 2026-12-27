# FResolutionData

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintLibraries/LimenGraphicSettingsLibrary.h"` |
| **Inherits** | Plain reflected struct |
| **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FResolutionData` pairs a pixel resolution with its display form (`"WidthxHeight"`) for the graphics settings Blueprint API. The numeric value is used when applying settings, while the text value is suitable for UI options. Construct from valid source data; the string parser uses checks rather than a recoverable parse result.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `ResolutionTextRepresentation` | `FString` | Empty for default-constructed UHT instance | `BlueprintReadOnly` | Text form such as `1920x1080`. |
| `Resolution` | `FIntPoint` | `FIntPoint(0)` | `BlueprintReadOnly` | Numeric pixel width and height. |

## Functions

### `FResolutionData`
```cpp
explicit FResolutionData(const FIntPoint& InResolution);
explicit FResolutionData(const FString& InResolution);
FResolutionData() = default;
```
* **Specifiers:** C++ constructors; default constructor is marked for UHT and documented as not intended for direct use.
* **Parameters:** `InResolution` is a numeric size or lowercase-`x` delimited text in `WxH` form.
* **Returns:** None.
* **Behavior:** Numeric construction stores the size and formats the text with decimal width/height. String construction finds `x`, checks that both sides are numeric, converts them to integers, and preserves the original string. Invalid input triggers `check` in checked builds rather than returning an error value.

### `GetResolution`
```cpp
const FIntPoint& GetResolution() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Const reference to the numeric pixel resolution.
* **Behavior:** Returns the stored `Resolution` field.

## Lifecycle & Usage Notes

This is a value struct and has no UObject ownership. For valid inputs use `WxH` with lowercase `x`; malformed strings are not safely rejected by a status return. Resolution application and supported-mode lookup are handled by [`ULimenGraphicSettingsLibrary`](limen-core-api-limen-graphic-settings-library.md).

## Related
* [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
* [Quick Start](limen-core-quickstart-graphics-and-pso.md)