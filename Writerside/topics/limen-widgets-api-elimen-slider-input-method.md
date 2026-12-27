# ELimenSliderInputMethod

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenSlider.h"` |
 **Inherits** | `uint8` |
 **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

`ELimenSliderInputMethod` chooses how pointer movement controls the slider value. The UMG property is converted to the corresponding `SLimenSlider` nested enum during Slate construction.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Drag` | `ELimenSliderInputMethod` | `0` | Enumerator | Changes value from pointer movement delta relative to the prior effective position. |
 `MousePosition` | `ELimenSliderInputMethod` | `1` | Enumerator | Maps the pointer's local position directly into the configured value range. |

## Functions

This enum declares no functions.

## Lifecycle & Usage Notes

The choice is consumed by `SLimenSlider` while handling pointer press and move events. It has no effect on keyboard input or numeric text commits.

## Related
* [ULimenSlider](limen-widgets-api-ulimen-slider.md)
* [SLimenSlider::ELimenSliderInputMethod](limen-widgets-api-slimen-slider-elimen-slider-input-method.md)
* [Slider](limen-widgets-system-slider.md)