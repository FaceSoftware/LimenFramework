# ELimenSliderDisplay

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenSlider.h"` |
 **Inherits** | `uint8` |
 **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

`ELimenSliderDisplay` selects the content shown beside the slider track. The UMG wrapper converts the selected mode to the matching Slate enum and supplies the associated text or image settings.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `None` | `ELimenSliderDisplay` | `0` | Enumerator | Adds no display content; the layout uses a spacer. |
 `Value` | `ELimenSliderDisplay` | `1` | Enumerator | Displays the formatted numeric value in an editable or read-only text control according to `bUserCanEditValue`. |
 `CustomImage` | `ELimenSliderDisplay` | `2` | Enumerator | Displays the configured custom image brush. |

## Functions

This enum declares no functions.

## Lifecycle & Usage Notes

The display widget is selected while `SLimenSlider::Construct` runs; changing the mode requires reconstruction to replace the text, image, or spacer child.

## Related
* [ULimenSlider](limen-widgets-api-ulimen-slider.md)
* [SLimenSlider::ELimenSliderDisplay](limen-widgets-api-slimen-slider-elimen-slider-display.md)
* [Slider](limen-widgets-system-slider.md)