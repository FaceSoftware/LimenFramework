# SLimenSlider::EOrientation

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Slate/SLimenSlider.h"` |
 **Inherits** | `uint8` |
 **Reflection** | Plain C++ nested enum |

## Purpose & Role

`SLimenSlider::EOrientation` selects the track's layout axis and the pointer coordinate used to calculate its value. The UMG-facing `ELimenSliderOrientation` mirrors these values for designer configuration.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Horizontal` | `SLimenSlider::EOrientation` | `0` | Enumerator | Uses local X for pointer mapping and horizontal fill scaling. |
 `Vertical` | `SLimenSlider::EOrientation` | `1` | Enumerator | Uses local Y for pointer mapping and vertical fill scaling. |

## Functions

This enum declares no functions.

## Lifecycle & Usage Notes

The orientation is cached from the Slate arguments during `Construct`; `OnHover` also selects the matching horizontal or vertical resize cursor.

## Related
* [SLimenSlider](limen-widgets-api-slimen-slider.md)
* [ELimenSliderOrientation](limen-widgets-api-elimen-slider-orientation.md)
* [Slider](limen-widgets-system-slider.md)