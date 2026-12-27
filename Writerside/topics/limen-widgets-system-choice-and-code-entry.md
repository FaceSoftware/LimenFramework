# Choice and Code Entry

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Entry Point** | `ULimenChoiceWidget`, `ULimenNumberPad` |
 **Dependencies** | `UMG`, `Slate`, `SlateCore` |

## Overview & Problem Solved

These are two ways to ask the player for an answer during gameplay:

* **`ULimenChoiceWidget`** shows a prompt with a list of options and reports the chosen one. You design the visuals in Blueprint.
* **`ULimenNumberPad`** is a self-built keypad (for example, a door code) that reports whether the entered code matches.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenChoiceWidget`](limen-widgets-api-ulimen-choice-widget.md) | `ULimenWidget` subclass. Data in through `SetChoicesData`, result out through `OnChoiceSelected`. |
 [`FGameplayChoiceScreenData`](limen-widgets-api-fgameplay-choice-screen-data.md) | `ChoicePrompt` (`FText`) and `Choices`. |
 [`FGameplayChoiceData`](limen-widgets-api-fgameplay-choice-data.md) | `Id` (`FName`) and `DisplayName` (`FText`). |
 [`ULimenNumberPad`](limen-widgets-api-ulimen-number-pad.md) | `UWidget` that builds a screen and a 3-column grid of `ULimenButton`s. |

### Number pad properties

 Property | Purpose |
 :--- | :--- |
 `Solution` | Accepted code (`FString`). |
 `MaxDigits` | Number of digit positions. Defaults to `0`. |
 `SubmitButtonText`, `ClearButtonText` | Button labels. |
 `ScreenBrush`, `ScreenFont` | Code display appearance. |
 `ButtonStyle`, `ButtonFont`, `ButtonPadding` | Button appearance. |

All are `EditAnywhere` and `protected`.

## Lifecycle & Data Flow

### Choice screen

1. The owner calls `SetChoicesData(Data)`.
2. It forwards the data to the `ChoiceDataReceived` `BlueprintImplementableEvent`. The C++ class does not keep a copy.
3. Your Blueprint builds the option buttons and calls `MakeChoice(ChoiceData)` when one is picked.
4. `MakeChoice` broadcasts `OnChoiceSelected`.

The widget does not hide itself, validate the choice, or prevent a second selection.

### Number pad

1. `RebuildWidget` creates the screen with `MaxDigits` dashes, then the buttons: digits 1–9 in three rows, and Submit, 0, Clear in the bottom row.
2. A digit button replaces the first `-` on the screen. Input is ignored when the screen is full, or when the button text is not a single digit.
3. **Clear** calls `ClearScreen()`, which refills the dashes.
4. **Submit** broadcasts `OnCodeSubmitted(ScreenText == Solution)`. The screen is not cleared.
5. `ReleaseSlateResources` unbinds the buttons and releases them and the screen.

Before the Slate widget is built, and after it is released, `ClearScreen` and the button handlers do nothing, so no result is broadcast.

The number pad's only public runtime members are `ClearScreen()` and `OnCodeSubmitted` (delegate type `FLimenNumberPadCodeSubmited`, spelled that way in code).

## Decoupling & Extension Points

* The choice screen exchanges only plain structs and `FName` identifiers, so gameplay code decides what each choice means.
* The choice layout is entirely defined by the Blueprint subclass.
* `ULimenNumberPad::NumberPressed`, `ClearPressed`, and `SubmitPressed` are protected virtuals.

## Limitations & Edge Cases

* `ChoiceDataReceived` cannot be implemented in C++. Without a Blueprint implementation, `SetChoicesData` does nothing.
* `ULimenChoiceWidget` keeps the base Z-order `0`, which places it **below** the HUD (`1`) and menus (`10`). Call `SetWidgetLevel` in a subclass constructor, or host it inside another widget.
* The choice widget does not change input mode, focus, or pause state.
* `Solution` must be exactly `MaxDigits` long. A shorter solution never matches because unused positions stay as dashes.
* With the defaults (`MaxDigits = 0`, empty `Solution`), pressing Submit reports success.
* The code is compared locally on the client. Do not treat it as a secure or server-authoritative check.
* Keypad settings are read when Slate is built.

## Related

* [Quick Start: Choice and Code Entry](limen-widgets-quickstart-choice-and-code-entry.md)
* [Widget Lifecycle](limen-widgets-system-widget-lifecycle.md)
* [Module Overview](limen-widgets-overview.md)
