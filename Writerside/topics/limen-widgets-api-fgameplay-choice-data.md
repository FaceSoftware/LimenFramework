# FGameplayChoiceData

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Widgets/LimenChoiceWidget.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FGameplayChoiceData` is the payload for one option shown by `ULimenChoiceWidget`. It contains a stable identifier for game logic and localized display text for the choice UI. The selected instance is passed unchanged through `OnChoiceSelected`.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Id` | `FName` | `NAME_None` | `BlueprintReadWrite` | Identifier returned to the listener when this choice is selected. |
 `DisplayName` | `FText` | `FText()` | `BlueprintReadWrite` | User-facing label for the option. |

## Functions

This struct declares no custom functions.

## Lifecycle & Usage Notes

Create and populate these values as part of `FGameplayChoiceScreenData`, pass the screen data to `ULimenChoiceWidget::SetChoicesData`, then handle the selected payload in the widget's `OnChoiceSelected` delegate.

## Related
* [ULimenChoiceWidget](limen-widgets-api-ulimen-choice-widget.md)
* [FGameplayChoiceScreenData](limen-widgets-api-fgameplay-choice-screen-data.md)