# SLimenSlider::ELimenSliderInputMethod

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Slate/SLimenSlider.h"` |
 **Inherits** | `uint8` |
 **Reflection** | Plain C++ nested enum |

## Purpose & Role

`SLimenSlider::ELimenSliderInputMethod` selects whether pointer movement changes the value incrementally or by mapping the pointer's local position to the slider range. The UMG wrapper maps its reflected enum to this nested type.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Drag` | `SLimenSlider::ELimenSliderInputMethod` | `0` | Enumerator | Applies pointer movement delta normalized by the local track dimension. |
 `MousePosition` | `SLimenSlider::ELimenSliderInputMethod` | `1` | Enumerator | Maps the pointer coordinate directly to the minimum-to-maximum range. |

## Functions

This enum declares no functions.

## Lifecycle & Usage Notes

The setting is read when handling pointer press and move events. Degenerate local dimensions are ignored to prevent division by zero.

## Related
* [SLimenSlider](limen-widgets-api-slimen-slider.md)
* [ELimenSliderInputMethod](limen-widgets-api-elimen-slider-input-method.md)
* [Slider](limen-widgets-system-slider.md)