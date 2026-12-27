# ULimenNumberPad

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenNumberPad.h"` |
 **Inherits** | `UWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenNumberPad` builds a three-column numeric keypad with a fixed-length placeholder code display, clear action, and submit action. It lets a Blueprint configure accepted code, digit count, button appearance, and labels, then reports whether the displayed code equals the configured solution. The implementation uses `ULimenButton` instances as child controls and holds them strongly for Slate lifetime management.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnCodeSubmitted` | `FLimenNumberPadCodeSubmited` | — | `BlueprintAssignable` | Broadcasts the comparison result on submit. |
 `SubmitButtonText` | `FText` | Not explicitly initialized here | `EditAnywhere, Category="Number Pad"` | Submit button label. |
 `ClearButtonText` | `FText` | Not explicitly initialized here | `EditAnywhere, Category="Number Pad"` | Clear button label. |
 `Solution` | `FString` | Not explicitly initialized here | `EditAnywhere, Category="Number Pad"` | Exact string compared against the entire display text. |
 `MaxDigits` | `int32` | Not explicitly initialized here | `EditAnywhere, Category="Number Pad"` | Number of dash placeholders and available digit slots. |
 `ScreenBrush` | `FSlateBrush` | Not explicitly initialized here | `EditAnywhere, Category="Number Pad"` | Image brush behind the displayed code. |
 `ButtonStyle` | `FButtonStyle` | Not explicitly initialized here | `EditAnywhere, Category="Number Pad"` | Style assigned to every digit, clear, and submit button. |
 `ButtonFont` | `FSlateFontInfo` | Not explicitly initialized here | `EditAnywhere, Category="Number Pad"` | Font assigned to button labels. |
 `ScreenFont` | `FSlateFontInfo` | Not explicitly initialized here | `EditAnywhere, Category="Number Pad"` | Font assigned to the code display. |
 `ButtonPadding` | `FMargin` | Not explicitly initialized here | `EditAnywhere, Category="Number Pad"` | Padding applied to each button grid slot. |

## Functions

### `ReleaseSlateResources`
```cpp
virtual void ReleaseSlateResources(bool bReleaseChildren) override;
```
* **Specifiers:** Public UMG lifecycle override
* **Behavior:** Calls the parent, removes this keypad's dynamic handlers from all valid child buttons, releases each button's Slate resources, resets the text block and strong references, and empties the digit-button array.

### `ClearScreen`
```cpp
void ClearScreen();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Behavior:** If the Slate display exists, replaces its text with `MaxDigits` hyphens. Before Slate rebuild or after resource release it is a no-op.

### `RebuildWidget`
```cpp
virtual TSharedRef<SWidget> RebuildWidget() override;
```
* **Specifiers:** Protected UMG override
* **Behavior:** Creates a 3-column grid, with the code display spanning all columns. It places `0`, submit, and clear in the bottom row and digits `1` through `9` in the three rows above. It assigns button labels, style, font, and click handlers, then returns the grid.

### `NumberPressed`
```cpp
UFUNCTION() virtual void NumberPressed(ULimenButton* Button);
```
* **Specifiers:** Protected reflected handler
* **Parameters:** Pressed digit button; ignored if null or if its displayed label is not exactly one ASCII digit.
* **Behavior:** Finds the first `-` in the display and replaces it with the digit. Does nothing if no display exists or all positions are filled.

### `ClearPressed`
```cpp
UFUNCTION() virtual void ClearPressed(ULimenButton* Button);
```
* **Specifiers:** Protected reflected handler
* **Behavior:** Calls `ClearScreen`; the button parameter is unused.

### `SubmitPressed`
```cpp
UFUNCTION() virtual void SubmitPressed(ULimenButton* Button);
```
* **Specifiers:** Protected reflected handler
* **Behavior:** If the display exists, compares its full current string (including any unfilled dashes) with `Solution` and broadcasts the boolean. The button parameter is unused.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnCodeSubmitted` | `FLimenNumberPadCodeSubmited(bool bIsCodeCorrect)` | Every submit click with a valid Slate screen, after exact string comparison with `Solution`. |

## Lifecycle & Usage Notes

Enter a positive `MaxDigits` and a solution string of the intended length. The keypad does not automatically reject partial entries; a submit with remaining hyphens is still compared and reported. The digit buttons are created in `RebuildWidget` and held through strong object pointers; `ReleaseSlateResources` removes delegate bindings before releasing them.

## Related
* [Choice and Code Entry](limen-widgets-system-choice-and-code-entry.md)
* [Quick Start: Choice and Code Entry](limen-widgets-quickstart-choice-and-code-entry.md)
* [ULimenButton](limen-widgets-api-ulimen-button.md)