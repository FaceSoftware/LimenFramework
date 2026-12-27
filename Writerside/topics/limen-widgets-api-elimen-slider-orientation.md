# ELimenSliderOrientation

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenSlider.h"` |
 **Inherits** | `uint8` |
 **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

`ELimenSliderOrientation` configures whether `ULimenSlider` lays out its track and adjacent display horizontally or vertically. Its values mirror the corresponding `SLimenSlider::EOrientation` values and are converted when the UMG wrapper builds the Slate widget.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Horizontal` | `ELimenSliderOrientation` | `0` | Enumerator | Places the slider along the horizontal axis. |
 `Vertical` | `ELimenSliderOrientation` | `1` | Enumerator | Places the slider along the vertical axis. |

## Functions

This enum declares no functions.

## Lifecycle & Usage Notes

The orientation is selected before `ULimenSlider::RebuildWidget` creates `SLimenSlider`. Slate uses the matching local X/Y coordinate, fill transform, and resize cursor for the selected orientation.

## Related
* [ULimenSlider](limen-widgets-api-ulimen-slider.md)
* [SLimenSlider::EOrientation](limen-widgets-api-slimen-slider-eorientation.md)
* [Slider](limen-widgets-system-slider.md)