# SLimenSlider::FValueColor

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Slate/SLimenSlider.h"` |
 **Inherits** | None |
 **Reflection** | Plain C++ nested struct |

## Purpose & Role

`SLimenSlider::FValueColor` maps an inclusive floating-point interval to a Slate color. The Slate slider searches the configured mappings when a value changes and applies the first range containing that value to its slider imagery and display.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Color` | `FSlateColor` | Not explicitly initialized | Public member | Color applied when `ValueRange` contains the slider value. |
 `ValueRange` | `FFloatRange` | Not explicitly initialized | Public member | Inclusive interval tested by `SetColorBasedOnValue`. |

## Functions

This struct declares no custom functions.

## Lifecycle & Usage Notes

Pass values through the `SLimenSlider` `ValueColors` Slate attribute. `ULimenSlider` uses its same-named Blueprint struct as the serializable representation and converts each array element before constructing Slate.

## Related
* [SLimenSlider](limen-widgets-api-slimen-slider.md)
* [FValueColor](limen-widgets-api-fvalue-color.md)