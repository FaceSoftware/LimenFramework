# ULimenSlider

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenSlider.h"` |
 **Inherits** | `UWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenSlider` is the UMG/designer wrapper for `SLimenSlider`, exposing numeric bounds, precision, text-entry settings, pointer mode, keyboard repeat, blink behavior, orientation, range colors, and Slate brushes as reflected properties. It forwards value and blink changes through Blueprint-assignable events and offers runtime setters for common value and input options.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnNewValueSet` | `FLimenSliderEvent` | — | `BlueprintAssignable` | Broadcasts input origin and new slider value. |
 `OnBlink` | `FLimenSliderBlinkEvent` | — | `BlueprintAssignable` | Broadcasts each blink phase state reported by Slate. |
 `bClampValueToDecimals` | `bool` | `true` | `EditAnywhere, Category="Input", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value")` | Rounds values to the configured decimal precision when Slate sanitizes them. |
 `bCanReceiveFocus` | `bool` | `false` | `EditAnywhere, Category="Input"` | Controls Slate keyboard focus support. |
 `SliderInputMethod` | `ELimenSliderInputMethod` | `MousePosition` | `EditAnywhere, Category="Input"` | Selects drag-delta or direct pointer-position input. |
 `InitialSliderValue` | `float` | `SliderMinValue` (`0`) | `EditAnywhere, Category="Input"` | Initial value supplied to Slate; constructor first assigns zero and then sets it to the min value. |
 `DecimalDigits` | `int32` | `1` | `EditAnywhere, Category="Input"` | Number of fractional digits for display and step-size calculation. |
 `SliderMinValue` | `float` | `0` | `EditAnywhere, Category="Input"` | Lower numeric bound. |
 `SliderMaxValue` | `float` | `1` | `EditAnywhere, Category="Input"` | Upper numeric bound. |
 `bUserCanEditValue` | `bool` | `false` | `EditAnywhere, Category="Input"` | Enables track pointer/keyboard input and numeric text editing; Slate creates the input detector in either state but hides it from hit testing when false. Smoothing is disabled when true. |
 `SliderKeyInputTimerExponent` | `float` | `1.f` | `EditAnywhere, Category="Input", meta=(ClampMin=0)` | Exponential keyboard-repeat acceleration parameter. |
 `StartingKeyInputInterval` | `float` | `1.f` seconds | `EditAnywhere, Category="Input", meta=(ClampMin=0)` | Initial repeat interval. |
 `MinKeyInputInterval` | `float` | `.2f` seconds | `EditAnywhere, Category="Input", meta=(ClampMin=0)` | Lower bound for keyboard-repeat interval. |
 `BlinkColor` | `FSlateColor` | Not explicitly initialized here | `EditAnywhere, Category="Blinking"` | Highlight used during the active blink phase. |
 `BlinkSpeed` | `float` | Not explicitly initialized here | `EditAnywhere, Category="Blinking", meta=(ClampMin="0")` | Active timer period used for blink phases. |
 `SliderOrientation` | `ELimenSliderOrientation` | `Horizontal` | `EditAnywhere, Category="Display"` | Layout direction of the slider and its adjacent display. |
 `bInvertFillDirection` | `bool` | `false` | `EditAnywhere, Category="Display"` | Reverses fill/pointer direction according to orientation. |
 `bSmoothInterpSliderToValue` | `bool` | `false` | `EditAnywhere, Category="Display", meta=(EditCondition="!bUserCanEditValue")` | Smoothly interpolates the fill. Construction also disables it when numeric editing is enabled. |
 `InterpSpeed` | `float` | `1.f` | `EditAnywhere, Category="Display", meta=(EditCondition="bSmoothInterpSliderToValue")` | Fill interpolation speed. |
 `BackgroundBrush` | `FSlateBrush` | Empty image brush with transparent tint | `EditAnywhere, Category="Display"` | Overall background behind slider and display. |
 `SliderBackgroundBrush` | `FSlateBrush` | Empty image brush with transparent tint | `EditAnywhere, Category="Display"` | Normal-state slider track. |
 `SliderBackgroundHoveredBrush` | `FSlateBrush` | Empty image brush with white tint alpha `.1` | `EditAnywhere, Category="Display"` | Track shown while hovered. |
 `SliderBackgroundPressedBrush` | `FSlateBrush` | Empty image brush with white tint alpha `.2` | `EditAnywhere, Category="Display"` | Track shown while pressed. |
 `BorderBrush` | `FSlateBrush` | Border brush, margin `1`, white tint | `EditAnywhere, Category="Display"` | Border around slider display. |
 `BorderPadding` | `FMargin` | Not explicitly initialized here | `EditAnywhere, Category="Display"` | Padding inside display border. |
 `SliderBrush` | `FSlateBrush` | Empty image brush with white tint | `EditAnywhere, Category="Display"` | Image used for the slider fill/thumb. |
 `SliderPadding` | `FMargin` | `FMargin(4.f)` | `EditAnywhere, Category="Display"` | Padding around the control. |
 `SliderDisplayMethod` | `ELimenSliderDisplay` | `Value` | `EditAnywhere, Category="Display"` | Chooses no extra content, numeric value, or custom image. |
 `ValueColors` | `TArray<FValueColor>` | Empty array | `EditAnywhere, Category="Display"` | Ordered range-to-color map; Slate applies the first range containing the current value. |
 `DisplayBoxWidth` | `float` | `100.f` | `EditAnywhere, Category="Display"` | Width assigned to the accompanying display box. |
 `DisplayHorizontalAlignment` | `TEnumAsByte<EHorizontalAlignment>` | `HAlign_Center` | `EditAnywhere, Category="Display"` | Horizontal alignment of display content. |
 `DisplayVerticalAlignment` | `TEnumAsByte<EVerticalAlignment>` | `VAlign_Center` | `EditAnywhere, Category="Display"` | Vertical alignment of display content. |
 `CustomImageBrush` | `FSlateBrush` | Not explicitly initialized here | `EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::CustomImage")` | Image displayed for `CustomImage` mode. |
 `TextColor` | `FSlateColor` | White | `EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value")` | Valid numeric text color. |
 `InvalidTextColor` | `FSlateColor` | Yellow | `EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value")` | Text color while a typed value is invalid. |
 `NumberTextFont` | `FSlateFontInfo` | Not explicitly initialized here | `EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value")` | Numeric editor/display font. |
 `NumberTextJustification` | `TEnumAsByte<ETextJustify::Type>` | Center | `EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value")` | Numeric text justification. |
 `NumberTextMargin` | `FMargin` | Not explicitly initialized here | `EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value")` | Padding around the numeric display. |

The reflected enums are [`ELimenSliderOrientation`](limen-widgets-api-elimen-slider-orientation.md) (`Horizontal`, `Vertical`), [`ELimenSliderInput`](limen-widgets-api-elimen-slider-input.md) (`Undefined`, `Code`, `Typed`, `MouseDrag`, `Keyboard`), [`ELimenSliderInputMethod`](limen-widgets-api-elimen-slider-input-method.md) (`Drag`, `MousePosition`), and [`ELimenSliderDisplay`](limen-widgets-api-elimen-slider-display.md) (`None`, `Value`, `CustomImage`). Each mirrors the corresponding enum nested in `SLimenSlider`.

## Functions

### `ReleaseSlateResources`
```cpp
virtual void ReleaseSlateResources(bool bReleaseChildren) override;
```
* **Specifiers:** Public UMG lifecycle override
* **Behavior:** Calls the parent implementation and resets the shared Slate slider.

### `GetValue` and `SetValue`
```cpp
float GetValue() const;
void SetValue(float NewValue);
```
* **Specifiers:** Both `UFUNCTION(BlueprintCallable)`
* **Returns:** `GetValue` delegates to Slate when constructed; before Slate exists it triggers `checkNoEntry()` and returns `NAN` as the fallback.
* **Behavior:** `SetValue` updates the live Slate slider when present, otherwise stores `InitialSliderValue`. Slate clamps and may round to decimal precision. Programmatic updates use input origin `Code` and do not broadcast `OnNewValueSet`.

### `SetValueRange`
```cpp
void SetValueRange(const FFloatRange& NewRange);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** A range with both lower and upper bounds; unbounded ranges are ignored.
* **Behavior:** Copies bounds into the UMG properties and updates the live Slate slider if valid.

### Decimal precision methods
```cpp
void SetDecimalDigitsCount(int32 NewDecimalDigits);
int32 GetDecimalDigitsCount() const;
```
* **Specifiers:** Both `UFUNCTION(BlueprintCallable)`
* **Behavior:** Setter stores precision and forwards it to Slate when constructed; Slate re-sanitizes the current actual value. Getter returns the stored precision.

### Blink methods
```cpp
void SetBlinkState(bool bNewState);
void SetBlinkColor(FSlateColor InColor);
bool IsBlinking() const;
```
* **Specifiers:** All are `UFUNCTION(BlueprintCallable)`
* **Behavior:** Blink-state setter has no effect before Slate construction. Color setter stores the color and forwards it when built. `IsBlinking` returns false when Slate is absent.

### Numeric editing methods
```cpp
void SetUserCanEditValue(bool bCanEdit);
bool UserCanEditValue() const;
```
* **Specifiers:** Both `UFUNCTION(BlueprintCallable)`
* **Behavior:** Setter returns if unchanged; otherwise stores the flag and forwards it to Slate. Getter reads the live Slate setting when available, otherwise returns the stored UMG property. Slate toggles the existing input detector's visibility, stops keyboard repeat and releases pointer capture when editing is disabled, resets the text display to the current value, then invalidates child order. The numeric editor's read-only state is bound to this setting.

### Step and interpolation methods
```cpp
virtual float GetStepSize() const;
void SetSmoothInterpSliderToValue(bool bValue);
bool SmoothInterpSliderToValue() const;
```
* **Specifiers:** `GetStepSize` is `UFUNCTION(BlueprintCallable)`; the interpolation methods are also `UFUNCTION(BlueprintCallable)`.
* **Returns:** Step size comes from Slate when constructed; before that `checkNoEntry()` runs and the fallback is `NAN`. The interpolation getter returns the stored flag.
* **Behavior:** Interpolation setter stores and forwards the value when Slate exists.

### `RebuildWidget`
```cpp
virtual TSharedRef<SWidget> RebuildWidget() override;
```
* **Specifiers:** Protected UMG override
* **Behavior:** Converts reflected enums and `FValueColor` entries to Slate types, passes all configured input/display/brush properties into `SLimenSlider`, and binds Slate value/blink callbacks back to this object.

### Slate callback handlers
```cpp
virtual void NewValueSet(float Value, SLimenSlider::ELimenSliderInput Input);
virtual void BlinkStateChanged(bool bIsBlinking);
```
* **Specifiers:** Protected C++ virtual methods
* **Behavior:** The value handler casts the Slate input origin to `ELimenSliderInput` and broadcasts `OnNewValueSet(input, value)`. The blink handler broadcasts `OnBlink(bIsBlinking)`.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnNewValueSet` | `FLimenSliderEvent(ELimenSliderInput InputType, float NewValue)` | When Slate reports a user-originated committed value update; programmatic `SetValue` passes `bShouldBroadcast=false`. |
 `OnBlink` | `FLimenSliderBlinkEvent(bool bBlink)` | On each blink phase toggle reported by Slate; starting/stopping the effect does not itself necessarily broadcast a state change. |

## Lifecycle & Usage Notes

Before Slate construction, `SetValue` stores the next initial value, while `GetValue` and `GetStepSize` are not safe query paths. `SetValueRange` silently ignores ranges without both bounds. The value display is read-only when `bUserCanEditValue` is false; entered text must parse as a finite number inside the configured bounds, and invalid input is rejected on commit. Editing can be enabled or disabled after construction because Slate retains the input detector and updates its visibility. Smoothing is disabled when editable input is enabled; a zero-width range produces zero fill percent in the Slate helper.

## Related
* [SLimenSlider](limen-widgets-api-slimen-slider.md)
* [FValueColor](limen-widgets-api-fvalue-color.md)
* [ELimenSliderOrientation](limen-widgets-api-elimen-slider-orientation.md)
* [ELimenSliderInput](limen-widgets-api-elimen-slider-input.md)
* [ELimenSliderInputMethod](limen-widgets-api-elimen-slider-input-method.md)
* [ELimenSliderDisplay](limen-widgets-api-elimen-slider-display.md)
* [Slider](limen-widgets-system-slider.md)
* [Quick Start: Slider](limen-widgets-quickstart-slider.md)