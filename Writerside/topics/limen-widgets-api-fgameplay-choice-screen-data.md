# FGameplayChoiceScreenData

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Widgets/LimenChoiceWidget.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FGameplayChoiceScreenData` describes the prompt and complete set of selectable options for a choice screen. `ULimenChoiceWidget::SetChoicesData` forwards this value to the Blueprint event that is responsible for presenting the data.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Choices` | `TArray<FGameplayChoiceData>` | Empty array | `BlueprintReadWrite` | Options the screen makes available. |
 `ChoicePrompt` | `FText` | `FText()` | `BlueprintReadWrite` | Prompt text shown above the options. |

## Functions

This struct declares no custom functions.

## Lifecycle & Usage Notes

Each option carries its own ID and display label. The widget does not itself construct controls in C++; its `ChoiceDataReceived` Blueprint event receives the full struct.

## Related
* [ULimenChoiceWidget](limen-widgets-api-ulimen-choice-widget.md)
* [FGameplayChoiceData](limen-widgets-api-fgameplay-choice-data.md)