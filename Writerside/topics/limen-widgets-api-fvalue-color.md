# FValueColor

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenSlider.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FValueColor` is the Blueprint- and designer-facing color-range record used by `ULimenSlider`. It mirrors the nested Slate mapping `SLimenSlider::FValueColor`, allowing UMG properties to serialize value intervals and convert them into the native form used by the Slate control.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Color` | `FSlateColor` | Default-constructed | `EditAnywhere` | Color associated with the value interval. |
 `ValueRange` | `FFloatRange` | Default-constructed | `EditAnywhere` | Inclusive interval associated with the color. |

## Functions

### `FValueColor`
```cpp
FValueColor() = default;
explicit FValueColor(const SLimenSlider::FValueColor& RawStruct);
```
* **Specifiers:** Public C++ constructors
* **Parameters:** The explicit conversion constructor accepts a native Slate range/color pair.
* **Behavior:** The default constructor leaves default member construction in place. The conversion constructor copies `Color` and `ValueRange` from the Slate struct.

### `operator=`
```cpp
FValueColor& operator=(const SLimenSlider::FValueColor& RawStruct);
```
* **Specifiers:** Public C++ assignment operator
* **Behavior:** Copies `Color` and `ValueRange` from the Slate value, then returns `*this`.

### `ConvertArray`
```cpp
static TArray<FValueColor> ConvertArray(const TArray<SLimenSlider::FValueColor>& List);
```
* **Specifiers:** Public static C++ helper
* **Returns:** A new UMG array with each source element converted in order.

### `ConvertArrayToRaw`
```cpp
static TArray<SLimenSlider::FValueColor> ConvertArrayToRaw(const TArray<FValueColor>& List);
```
* **Specifiers:** Public static C++ helper
* **Returns:** A new Slate array with each source element copied in order.

## Lifecycle & Usage Notes

Conversion helpers reserve output capacity equal to input count and do not filter or reorder entries. During Slate color selection, the first mapping whose range contains the slider value wins.

## Related
* [ULimenSlider](limen-widgets-api-ulimen-slider.md)
* [SLimenSlider::FValueColor](limen-widgets-api-slimen-slider-fvalue-color.md)