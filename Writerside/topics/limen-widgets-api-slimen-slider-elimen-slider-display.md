# SLimenSlider::ELimenSliderDisplay

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Slate/SLimenSlider.h"` |
 **Inherits** | `uint8` |
 **Reflection** | Plain C++ nested enum |

## Purpose & Role

`SLimenSlider::ELimenSliderDisplay` selects the additional Slate child beside the slider track. The UMG wrapper converts its reflected display mode to this enum when constructing the Slate control.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `None` | `SLimenSlider::ELimenSliderDisplay` | `0` | Enumerator | Uses a spacer in the display slot. |
 `Value` | `SLimenSlider::ELimenSliderDisplay` | `1` | Enumerator | Creates an `SEditableText` configured with formatted current value and read-only state. |
 `CustomImage` | `SLimenSlider::ELimenSliderDisplay` | `2` | Enumerator | Creates an image using the configured custom brush. |

## Functions

This enum declares no functions.

## Lifecycle & Usage Notes

`Construct` selects and creates the display child once. Value-mode editor permissions are driven by `bUserCanEditValue`; changing the display mode itself requires rebuilding the Slate widget.

## Related
* [SLimenSlider](limen-widgets-api-slimen-slider.md)
* [ELimenSliderDisplay](limen-widgets-api-elimen-slider-display.md)
* [Slider](limen-widgets-system-slider.md)