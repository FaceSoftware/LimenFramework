# SLimenSlider

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Slate/SLimenSlider.h"` |
 **Inherits** | `SCompoundWidget` |
 **Reflection** | Plain C++ Slate widget |

## Purpose & Role

`SLimenSlider` implements the slider control rendered by `ULimenSlider`. It combines a track/fill, optional numeric editor or image display, pointer/keyboard input, range clamping and decimal formatting, color-by-range, blinking, and optional smooth fill interpolation. It is constructed through Slate arguments; the UMG wrapper owns the resulting shared widget and translates its callbacks into Blueprint delegates.

## Properties

`FArguments` construction inputs:

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnNewValueSet` | `FNewValueSet(float Value, ELimenSliderInput Input)` | Unbound | `SLATE_EVENT` | Receives scheduled user value changes and input origin. |
 `OnBlinkStateChanged` | `FBlinkEvent(bool bIsBlinking)` | Unbound | `SLATE_EVENT` | Receives blink phase changes. |
 `bCanReceiveFocus` | `bool` | Type default; no explicit argument default in header | `SLATE_ARGUMENT` | Enables keyboard focus. |
 `SliderDisplayMethod` | `ELimenSliderDisplay` | Type default; no explicit argument default in header | `SLATE_ARGUMENT` | Chooses no display, numeric value, or custom image. |
 `SliderOrientation` | `EOrientation` | Type default; no explicit argument default in header | `SLATE_ARGUMENT` | Horizontal or vertical control layout. |
 `bInvertFillDirection` | `bool` | Type default; no explicit argument default in header | `SLATE_ARGUMENT` | Reverses the pointer/fill direction. |
 `bSmoothInterpSliderToValue`, `InterpSpeed` | `bool`, `float` | Type defaults; no explicit argument defaults in header | `SLATE_ARGUMENT` | Enables smooth fill interpolation and supplies its speed. Construction disables smoothing when numeric text editing is enabled. |
 `bUserCanEditValue` | `bool` | Type default; no explicit argument default in header | `SLATE_ARGUMENT` | The input detector is created in either state but is hit-test invisible when false; the numeric `SEditableText` is read-only while false. Smoothing is disabled when true. |
 `InitialSliderValue` | `float` | Type default; no explicit argument default in header | `SLATE_ARGUMENT` | Initial value passed through the value sanitizer. |
 `bClampValueToDecimals` | `bool` | Type default; no explicit argument default in header | `SLATE_ARGUMENT` | Applies decimal rounding during value sanitization. |
 `SliderInputMethod` | `ELimenSliderInputMethod` | Unset attribute; no explicit default in header | `SLATE_ATTRIBUTE` | Selects drag delta or direct mouse position. |
 `DecimalDigits` | `int32` | Unset attribute; no explicit default in header | `SLATE_ATTRIBUTE` | Numeric precision and keyboard step. |
 `SliderMinValue`, `SliderMaxValue` | `float` | Unset attributes; no explicit defaults in header | `SLATE_ATTRIBUTE` | Inclusive slider limits used for clamp and coordinate mapping. |
 `BackgroundBrush`, `SliderBackgroundBrush`, `SliderBackgroundHoveredBrush`, `SliderBackgroundPressedBrush` | `const FSlateBrush*` | Unset attributes; no explicit defaults in header | `SLATE_ATTRIBUTE` | Root background and normal/hover/pressed track images. |
 `BorderBrush`, `BorderPadding` | `const FSlateBrush*`, `FMargin` | Unset attributes; no explicit defaults in header | `SLATE_ATTRIBUTE` | Border and inner padding around the accompanying display. |
 `SliderBrush`, `SliderPadding` | `const FSlateBrush*`, `FMargin` | Unset attributes; no explicit defaults in header | `SLATE_ATTRIBUTE` | Fill image and padding around the slider track. |
 `BlinkColor`, `BlinkSpeed` | `FSlateColor`, `float` | Unset attributes; no explicit defaults in header | `SLATE_ATTRIBUTE` | Blink highlight and timer period. |
 `ValueColors` | `TArray<SLimenSlider::FValueColor>` | Unset attribute; no explicit default in header | `SLATE_ATTRIBUTE` | Ordered value-to-color ranges. |
 `DisplayBoxWidth`, `DisplayHorizontalAlignment`, `DisplayVerticalAlignment` | `float`, `TEnumAsByte<EHorizontalAlignment>`, `TEnumAsByte<EVerticalAlignment>` | Unset attributes; no explicit defaults in header | `SLATE_ATTRIBUTE` | Size/alignment of the adjacent display. |
 `CustomImageBrush` | `const FSlateBrush*` | Unset attribute; no explicit default in header | `SLATE_ATTRIBUTE` | Image used for `CustomImage` mode. |
 `TextColor`, `InvalidTextColor` | `FSlateColor` | Unset attributes; no explicit defaults in header | `SLATE_ATTRIBUTE` | Valid and invalid numeric-entry colors. |
 `NumberTextFont`, `NumberTextJustification`, `NumberTextMargin` | `FSlateFontInfo`, `TEnumAsByte<ETextJustify::Type>`, `FMargin` | Unset attributes; no explicit defaults in header | `SLATE_ATTRIBUTE` | Numeric display style and spacing. |
 `SliderKeyInputTimerExponent`, `StartingKeyInputInterval`, `MinKeyInputInterval` | `float` | Unset attributes; no explicit defaults in header | `SLATE_ATTRIBUTE` | Repeat acceleration and interval limits for held keyboard input. |

Nested public enums: [`EOrientation`](limen-widgets-api-slimen-slider-eorientation.md) (`Horizontal`, `Vertical`); [`ELimenSliderInput`](limen-widgets-api-slimen-slider-elimen-slider-input.md) (`Undefined = 0`, `Code = 1`, `Typed = 2`, `MouseDrag = 3`, `Keyboard = 4`); [`ELimenSliderInputMethod`](limen-widgets-api-slimen-slider-elimen-slider-input-method.md) (`Drag`, `MousePosition`); [`ELimenSliderDisplay`](limen-widgets-api-slimen-slider-elimen-slider-display.md) (`None`, `Value`, `CustomImage`). The public nested mapping struct is documented separately as [SLimenSlider::FValueColor](limen-widgets-api-slimen-slider-fvalue-color.md).

## Functions

### `SLimenSlider` and `Construct`
```cpp
SLimenSlider();
void Construct(const FArguments& InArgs);
```
* **Specifiers:** C++ constructor and Slate construction method
* **Behavior:** The constructor initializes value to zero, orientation to horizontal, focus/input/animation flags to false, and timing/interpolation values to zero. `Construct` caches arguments, creates an input detector whose visibility depends on `bUserCanEditValue`, creates the selected display (`SEditableText`, `SImage`, or spacer), builds orientation-specific track/display layout, stores event callbacks, and sanitizes the initial value without broadcasting. The text editor's read-only lambda also follows the edit flag.

### Keyboard and focus methods
```cpp
virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
virtual bool SupportsKeyboardFocus() const override;
```
* **Behavior:** A non-repeat Left/Right or gamepad D-pad key sets a negative/positive step multiplier, advances once immediately, then starts accelerated repeats; corresponding key-up clears the multiplier. Enter or gamepad bottom-face focuses the text editor when present. Other keys fall through to the parent. Focus support returns the constructor argument.

### Value and precision methods
```cpp
float GetValue() const;
void SetValue(float NewValue);
void SetValueRange(const FFloatRange& NewRange);
void SetDecimalDigitsCount(int32 NewDecimalDigits);
int32 GetDecimalDigitsCount() const;
virtual float GetStepSize() const;
```
* **Returns:** `GetValue` returns the sanitized value; precision returns the current attribute. Step size is `10^(-DecimalDigits)`.
* **Behavior:** `SetValue` sanitizes as a programmatic (`Code`) change and does not broadcast. `SetValueRange` updates the range only when both bounds exist, then re-sanitizes the current actual value. Changing decimal digits also re-sanitizes. Sanitization clamps to min/max and optionally rounds to configured digits.

### Blink and editor methods
```cpp
void SetBlinkState(bool bNewState);
void SetBlinkColor(const FSlateColor& InColor);
bool IsBlinking() const;
void SetUserCanEditValue(bool bCanEdit);
bool UserCanEditValue() const;
void SetSmoothInterpSliderToValue(bool bValue);
bool SmoothInterpSliderToValue() const;
```
* **Behavior:** Blink start registers a timer; stop unregisters it and reapplies range color. Blink color updates the attribute and reapplies the active phase if needed. Blink getter returns the active flag. Editing setter changes the flag and detector visibility; disabling editing stops keyboard repeat, releases active pointer capture, restores the displayed value, and invalidates child order. Getter returns the current flag. Smoothing setter stores its flag; its getter also returns false when editing is enabled.

### Pointer and text handlers
```cpp
virtual void OnHover(const FGeometry& InGeometry, const FPointerEvent& Event);
virtual void OnUnHover(const FPointerEvent& Event);
virtual FReply OnPressed(const FGeometry& InGeometry, const FPointerEvent& Event);
virtual FReply OnReleased(const FGeometry& InGeometry, const FPointerEvent& Event);
virtual FReply OnMoved(const FGeometry& InGeometry, const FPointerEvent& Event);
virtual void TextValueChanged(const FText& InText);
virtual void TextValueCommited(const FText& InText, ETextCommit::Type CommitType);
virtual void ValueChanged(ELimenSliderInput InputType, float NewValue);
```
* **Specifiers:** Protected C++ handlers; the pointer methods are bound to the `SMouseDetector` created by `Construct`, which is hit-test invisible when editing is disabled.
* **Behavior:** Hover changes the cursor to `ResizeLeftRight` for horizontal sliders or `ResizeUpDown` for vertical sliders and applies the hovered track brush. Unhover restores the normal track when not dragging and marks the cursor for restoration; the cursor is restored during release when that flag is set. Left press captures the mouse and, in `MousePosition` mode, maps the pointer coordinate to the range; release clears drag state and capture. Pointer movement in position mode maps local coordinates; `Drag` mode computes a delta from the previous screen position and advances that origin only after the value changes. Text edits color invalid values and strip a trailing nonnumeric character; commit restores the previous actual value if invalid, otherwise clamps and submits it as `Typed`. `ValueChanged` applies the first matching value color unless blink highlighting is active.

### Internal value, display, and timer helpers
```cpp
bool ValidateTextInput(const FString& InputText) const;
FText GetValueAsText() const;
void UpdateSliderPositionWithDelta(const FGeometry& MyGeometry, const FVector2D& Delta);
void UpdateSliderPositionWithCursorPosition(const FGeometry& MyGeometry, const FVector2D& LocalMouseCoords);
void SetValueInternal(ELimenSliderInput InputType, float Value, bool bShouldBroadcast, bool bForceUpdate = false);
EActiveTimerReturnType SetBlink(double InCurrentTime, float InDeltaTime);
void SetColorBasedOnValue(float Value);
float GetSliderKeyInputTickTime();
EActiveTimerReturnType TickChangeSliderValue(double InCurrentTime, float InDeltaTime);
EActiveTimerReturnType SafeBroadcastValueSet(double InCurrentTime, float InDeltaTime);
EActiveTimerReturnType TickSmoothInterpSliderValue(double InCurrentTime, float InDeltaTime);
```
* **Specifiers:** Private C++ helpers
* **Behavior:** Text validation requires nonempty numeric, finite input inside bounds. Formatting uses fixed fractional digits without grouping. Internal value setting clamps and optionally rounds, updates fill/text, calls `ValueChanged`, and schedules a deferred callback when requested. Blink alternates between range color and blink color, reporting each phase. Color selection uses the first matching configured range; before searching, it restores the default white image/background tint and configured text color, so unmatched values do not retain a previous range tint. Keyboard timer interval decays exponentially from start toward minimum and reports repeated updates with `ELimenSliderInput::Keyboard`. Safe broadcast invokes the pending value callback once. Smooth-fill timer interpolates normalized fill toward the current range percentage, with zero-width ranges producing a zero fill fraction.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `FNewValueSet` / `OnNewValueSet` | `void(float Value, ELimenSliderInput Input)` | Deferred timer callback after a changed value submitted with `bShouldBroadcast=true`; programmatic `SetValue` does not request it. |
 `FBlinkEvent` / `OnBlinkStateChanged` | `void(bool bIsBlinking)` | At each timer-driven transition between blink color and range color; not necessarily at start/stop itself. |

## Lifecycle & Usage Notes

The mouse detector is created in both edit states and toggled between visible and hit-test-invisible. Numeric editor input is read-only while `bUserCanEditValue` is false. Pointer coordinates map horizontally by local X and vertically by local Y; near-zero dimensions are ignored. In `Drag` input mode, movement accumulates from the last position that changed the slider value; vertical drag uses local height as its divisor.

The fill fraction helper returns zero for a zero-width range. Color ranges are checked in array order, and unmatched values use the restored default tint. Keyboard input accepts horizontal arrows and gamepad D-pad left/right; repeat speed depends on the configured exponent and intervals.

## Related
* [ULimenSlider](limen-widgets-api-ulimen-slider.md)
* [SLimenSlider::FValueColor](limen-widgets-api-slimen-slider-fvalue-color.md)
* [EOrientation](limen-widgets-api-slimen-slider-eorientation.md)
* [ELimenSliderInput](limen-widgets-api-slimen-slider-elimen-slider-input.md)
* [ELimenSliderInputMethod](limen-widgets-api-slimen-slider-elimen-slider-input-method.md)
* [ELimenSliderDisplay](limen-widgets-api-slimen-slider-elimen-slider-display.md)
* [Slider](limen-widgets-system-slider.md)
* [Quick Start: Slider](limen-widgets-quickstart-slider.md)