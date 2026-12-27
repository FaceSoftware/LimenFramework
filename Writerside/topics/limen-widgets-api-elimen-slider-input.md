# ELimenSliderInput

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenSlider.h"` |
 **Inherits** | `uint8` |
 **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

`ELimenSliderInput` identifies the origin of a value reported by the slider. `ULimenSlider::NewValueSet` converts Slate's nested input enum to this Blueprint-visible enum before broadcasting `OnNewValueSet`.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Undefined` | `ELimenSliderInput` | `0` | Enumerator | No input origin was specified. |
 `Code` | `ELimenSliderInput` | `1` | Enumerator | Value was set programmatically. |
 `Typed` | `ELimenSliderInput` | `2` | Enumerator | Value was committed from text entry. |
 `MouseDrag` | `ELimenSliderInput` | `3` | Enumerator | Value was changed by pointer interaction. |
 `Keyboard` | `ELimenSliderInput` | `4` | Enumerator | Value was changed by keyboard or gamepad direction input. |

## Functions

This enum declares no functions.

## Lifecycle & Usage Notes

Programmatic `SetValue` uses `Code` internally but does not broadcast `OnNewValueSet`; user-submitted value changes report their corresponding input origin. The enumerator numeric values are explicitly mirrored from `SLimenSlider::ELimenSliderInput`.

## Related
* [ULimenSlider](limen-widgets-api-ulimen-slider.md)
* [SLimenSlider::ELimenSliderInput](limen-widgets-api-slimen-slider-elimen-slider-input.md)
* [Slider](limen-widgets-system-slider.md)