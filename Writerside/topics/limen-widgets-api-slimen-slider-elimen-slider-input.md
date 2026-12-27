# SLimenSlider::ELimenSliderInput

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Slate/SLimenSlider.h"` |
 **Inherits** | `uint8` |
 **Reflection** | Plain C++ nested enum |

## Purpose & Role

`SLimenSlider::ELimenSliderInput` labels the origin passed to Slate's value-change callback. `ULimenSlider` converts this enum to the reflected `ELimenSliderInput` before broadcasting its Blueprint event.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Undefined` | `SLimenSlider::ELimenSliderInput` | `0` | Enumerator | Unspecified input origin. |
 `Code` | `SLimenSlider::ELimenSliderInput` | `1` | Enumerator | Programmatic value assignment. |
 `Typed` | `SLimenSlider::ELimenSliderInput` | `2` | Enumerator | Committed numeric text entry. |
 `MouseDrag` | `SLimenSlider::ELimenSliderInput` | `3` | Enumerator | Pointer-driven value change, including direct-position mode. |
 `Keyboard` | `SLimenSlider::ELimenSliderInput` | `4` | Enumerator | Keyboard or gamepad direction-key repeat. |

## Functions

This enum declares no functions.

## Lifecycle & Usage Notes

`SetValueInternal` uses the supplied input type when it schedules `OnNewValueSet`. Programmatic `SetValue` does not request that broadcast, while pointer, text-commit, and keyboard updates request it when the sanitized value changes.

## Related
* [SLimenSlider](limen-widgets-api-slimen-slider.md)
* [ELimenSliderInput](limen-widgets-api-elimen-slider-input.md)
* [Slider](limen-widgets-system-slider.md)