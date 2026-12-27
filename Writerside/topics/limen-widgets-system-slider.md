# Slider

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Entry Point** | `ULimenSlider` |
 **Dependencies** | `UMG`, `Slate`, `SlateCore`, `InputCore`; `LimenCore` (private: rounding and logging) |

## Overview & Problem Solved

The slider combines a value bar with a numeric text box or image, range-based colors, a blink effect, smooth fill interpolation, and accelerating keyboard/D-pad repeat. It can be read-only (a meter) or editable.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenSlider`](limen-widgets-api-ulimen-slider.md) | UMG wrapper: designer properties, Blueprint API, delegates. |
 [`SLimenSlider`](limen-widgets-api-slimen-slider.md) | Slate implementation: value model, layout, input, timers. |
 [`SMouseDetector`](limen-widgets-api-smouse-detector.md) | Transparent overlay that forwards pointer events. Always created; hit-test invisible while editing is disabled. |
 [`FValueColor`](limen-widgets-api-fvalue-color.md) / [`SLimenSlider::FValueColor`](limen-widgets-api-slimen-slider-fvalue-color.md) | `FSlateColor` for a `FFloatRange` of values (UMG and Slate forms). |
 `ELimenSliderOrientation` | `Horizontal`, `Vertical`. |
 `ELimenSliderInput` | `Undefined`, `Code`, `Typed`, `MouseDrag`, `Keyboard`. |
 `ELimenSliderInputMethod` | `Drag`, `MousePosition`. |
 `ELimenSliderDisplay` | `None`, `Value`, `CustomImage`. |

### Main defaults

 Property | Default |
 :--- | :--- |
 `SliderMinValue` / `SliderMaxValue` | `0` / `1` |
 `InitialSliderValue` | Minimum |
 `DecimalDigits` | `1` |
 `bClampValueToDecimals` | `true` (only applied in `Value` display mode) |
 `bUserCanEditValue` | `false` |
 `bCanReceiveFocus` | `false` |
 `SliderInputMethod` | `MousePosition` |
 `SliderOrientation` | `Horizontal` |
 `SliderDisplayMethod` | `Value` |
 `DisplayBoxWidth` | `100` |
 `bSmoothInterpSliderToValue` / `InterpSpeed` | `false` / `1` |
 `SliderKeyInputTimerExponent` / `StartingKeyInputInterval` / `MinKeyInputInterval` | `1` / `1.0 s` / `0.2 s` |
 `BlinkSpeed` | `0` (not set by the constructor) |

## Lifecycle & Data Flow

### Construction

`ULimenSlider::RebuildWidget` converts the properties and creates `SLimenSlider`. The initial value is clamped and sanitized without broadcasting.

### Value pipeline

Every change goes through `SetValueInternal`:

1. Clamp to `[min, max]`, and round to `DecimalDigits` when clamping to decimals is active.
2. If the result differs from the current value, store it and apply the first matching `ValueColors` entry (unless blinking). Inclusivity follows the bound types of each range; `FFloatRange(A, B)` excludes `B`.
3. For user input, schedule a one-shot timer. Changes within a frame are coalesced into one `OnNewValueSet(InputType, NewValue)` broadcast.
4. Update the fill (a render-scale transform) and the text. An empty range (`min == max`) draws an empty fill.

**Programmatic changes (`SetValue`, `SetValueRange`, `SetDecimalDigitsCount`) do not broadcast `OnNewValueSet`.**

### Smooth interpolation

With `bSmoothInterpSliderToValue` set, one active timer moves the fill from its current position toward the new value with `FInterpTo` and `InterpSpeed`. It is suppressed while the slider is user-editable. `ULimenSlider::SmoothInterpSliderToValue()` returns the stored property, while the `SLimenSlider` method returns whether interpolation is in effect.

### Input

 Input | Requirement | Behavior |
 :--- | :--- | :--- |
 Left mouse on the track | `bUserCanEditValue` | `MousePosition` sets the value from the cursor on press and while dragging. `Drag` changes it relative to pointer movement. Both capture the mouse and report `MouseDrag`. |
 Left/Right arrows, D-pad left/right | Editable and focused | Steps by `10^-DecimalDigits`, then repeats. Reported as `Keyboard`. |
 Enter / gamepad bottom face button | Editable, focused, `Value` display | Moves focus to the text box. |
 Text entry | Editable, `Value` display | Valid in-range text is committed as `Typed`. Other text reverts. |

In `Drag` mode, small movements accumulate until they are large enough to change the rounded value.

When `bUserCanEditValue` is `false`, the detector ignores the pointer, the text box is read-only, and arrow presses are passed on for navigation.

The repeat interval is `Min + (Start - Min) * exp(-Exponent * RepeatCount)`.

While typing, out-of-range numbers use `InvalidTextColor`, and the last character is removed when the text is not numeric.

<!-- TODO: verify that decimal and negative values can be committed. TextValueCommited first tests FText::IsNumeric, which may accept digits only, and culture-specific decimal separators may also be rejected. -->

`SetUserCanEditValue(false)` takes effect on a live slider: it stops key repeat, cancels a drag (releasing all pointer capture), restores the brush and cursor, and discards uncommitted text.

### Blinking

`SetBlinkState(true)` starts a timer whose period is `BlinkSpeed` seconds. It alternates between `BlinkColor` and the value color, and broadcasts `OnBlink(bool)` on each toggle. `SetBlinkState(false)` stops the timer and restores the matching range color, or the default colors if no range matches. It does not broadcast a final `OnBlink(false)`.

### Runtime API

 Function | Before Slate is built |
 :--- | :--- |
 `SetValue` | Stored as the initial value |
 `SetValueRange` (needs both bounds), `SetDecimalDigitsCount`, `SetUserCanEditValue`, `SetSmoothInterpSliderToValue`, `SetBlinkColor` | Stored (all also apply to a live slider) |
 `SetBlinkState` | Ignored |
 `GetValue`, `GetStepSize` | **`checkNoEntry()`**, returns `NAN` |
 `IsBlinking` | `false` |
 `UserCanEditValue`, `GetDecimalDigitsCount`, `SmoothInterpSliderToValue` | Stored property |

## Decoupling & Extension Points

* `ULimenSlider::NewValueSet` and `BlinkStateChanged` are protected virtuals. `GetStepSize` is virtual.
* `SLimenSlider` exposes virtual pointer handlers, `TextValueChanged`, `TextValueCommited`, `ValueChanged`, and `GetStepSize` for Slate subclasses.

## Limitations & Edge Cases

<!-- BUG: SLimenSlider::SetValueInternal passes the previous LastInputType to ValueChanged instead of the current InputType. -->
* A Slate subclass that overrides `ValueChanged` receives the input type of the previous user change, not the current one. `OnNewValueSet` reports the correct type.
* If focus is lost while an arrow key is held, the key-up can be missed and the value keeps stepping.
* Left/right key releases are consumed even when the slider is read-only.
* `SetBlinkColor` during an active highlight briefly restores the value color and broadcasts `OnBlink(false)`.
* Values set with `SetValue` after construction are not saved to `InitialSliderValue`. A Slate rebuild reverts them.
* Vertical sliders still respond to left/right keys, not up/down.

## Related

* [Quick Start: Slider](limen-widgets-quickstart-slider.md)
* [Module Overview](limen-widgets-overview.md)
