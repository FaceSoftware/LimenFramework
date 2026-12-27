# SLimenButton

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Slate/SLimenButton.h"` |
 **Inherits** | `SCompoundWidget` |
 **Reflection** | Plain C++ Slate widget |

## Purpose & Role

`SLimenButton` composes a native Slate `SButton` with an overlaid text/icon display and an optional `SRetainerWidget` material effect. It tracks selected state and exposes button, focus, pointer, drag/drop, and state-change Slate delegates. `ULimenButton` is the Blueprint-facing wrapper that constructs it.

## Properties

`FArguments` accepts the following Slate inputs; these are construction attributes/events rather than UObject properties.

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnClicked`, `OnDoubleClicked` | `FOnClicked` | Unbound | `SLATE_EVENT` | Click and double-click replies passed to the underlying button / wrapper. |
 `OnPressed`, `OnReleased` | `FSimpleDelegate` | Unbound | `SLATE_EVENT` | Button press/release callbacks. |
 `OnHovered`, `OnUnhovered` | `FSimpleDelegate` | Unbound | `SLATE_EVENT` | Pointer enter/leave callbacks. |
 `OnReceivedFocus`, `OnLostFocus` | `FSimpleDelegate` | Unbound | `SLATE_EVENT` | Keyboard focus callbacks. |
 `OnSlateButtonDragDetected` | `FOnDragDetected` | Unbound | `SLATE_EVENT` | Drag detection event. |
 `OnSlateButtonDragEnter`, `OnSlateButtonDragLeave`, `OnSlateButtonDragOver` | `FOnDragEnter`, `FOnDragLeave`, `FOnDragOver` | Unbound | `SLATE_EVENT` | Drag enter/leave/over events. |
 `OnSlateButtonDrop` | `FOnDrop` | Unbound | `SLATE_EVENT` | Drop event. |
 `OnSelectedStateChange` | `FOnSelect(bool bIsSelected)` | Unbound | `SLATE_EVENT` | Callback for actual selected-state changes. |
 `ButtonStyle`, `ButtonSelectedStyle` | `const FButtonStyle*` Slate attributes | Null pointers unless provided | `SLATE_ATTRIBUTE` | Normal and selected styles; selection updates the underlying button style. |
 `bIsFocusable` | `bool` | `false` | `SLATE_ATTRIBUTE`; retained as a protected member | Enables Slate keyboard focus. |
 `Text` | `FText` | Default-constructed | `SLATE_ATTRIBUTE` | Label content. |
 `TextHorizontalAlignment`, `TextVerticalAlignment` | `EHorizontalAlignment`, `EVerticalAlignment` | Slate attribute defaults | `SLATE_ATTRIBUTE` | Label placement in the overlay. |
 `Font`, `TextColor`, `TextMargin`, `TextJustification` | `FSlateFontInfo`, `FSlateColor`, `FMargin`, `ETextJustify::Type` | Slate attribute defaults | `SLATE_ATTRIBUTE` | Label appearance and spacing. |
 `bUseIcon`, `bOnlyShowIconOnHoverOrSelected` | `bool` | `false` in the Slate constructor / unset argument defaults | `SLATE_ATTRIBUTE` | Enables the icon and restricts it to hover/selected states. |
 `IconBrush`, `IconMargin` | `const FSlateBrush*`, `FMargin` | Null brush / unset margin | `SLATE_ATTRIBUTE` | Optional image and its padding. |
 `bUseEffectOnHover`, `bUseEffectOnClick` | `bool` | `false` in constructor | `SLATE_ATTRIBUTE` | Enables retainer material effect triggers. |
 `TextureParameter`, `ToggleParameter` | `FName` | Default name | `SLATE_ATTRIBUTE` | Texture and scalar parameter names passed to the retainer/material. |
 `EffectMaterial` | `TWeakObjectPtr<UMaterialInterface>` | Null weak object | `SLATE_ATTRIBUTE` | Material installed on the retainer. |
 `EffectDurationSeconds` | `float` | `0` in constructor | `SLATE_ATTRIBUTE` | Active timer duration before resetting the scalar toggle parameter. |
 `ButtonId` | `FName` | `NAME_None` | `SLATE_ARGUMENT` | Owner-assigned identifier returned by `GetButtonId`. |

The only declared protected data member is `bIsFocusable`; the remaining runtime state is private.

## Functions

### `SLimenButton` and `Construct`
```cpp
SLimenButton();
void Construct(const FArguments& InArgs);
```
* **Specifiers:** C++ constructor and Slate construction method
* **Behavior:** Constructor initializes focus, icon-on-hover, selection, effect toggles and duration to false/zero, and style pointers to null. `Construct` caches arguments, builds text plus optional icon in a horizontal box, optionally wraps content in a retainer, then overlays that content over a Slate button and binds the supplied events.

### `SupportsKeyboardFocus`
```cpp
virtual bool SupportsKeyboardFocus() const override;
```
* **Returns:** The stored `bIsFocusable` value.

### `OnFocusReceived`
```cpp
virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
```
* **Behavior:** If the inner button exists, returns a handled reply that transfers user focus to it using the original focus cause; otherwise calls the compound-widget implementation.

### `OnMouseButtonDown` and `OnMouseButtonDoubleClick`
```cpp
virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
virtual FReply OnMouseButtonDoubleClick(const FGeometry& InMyGeometry, const FPointerEvent& InMouseEvent) override;
```
* **Behavior:** Mouse down starts the click effect when enabled and returns handled if an effect could start; otherwise uses the base behavior. A left-button double-click executes `OnDoubleClicked` when bound and returns its handled reply; otherwise falls back to the base implementation.

### `OnMouseEnter` and `OnMouseLeave`
```cpp
virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
```
* **Behavior:** Entry reveals an icon configured to show only on hover/selection, starts the hover effect when enabled, and calls the parent. Exit calls the parent and hides the icon only when it is not selected. Exit does not directly stop an already running effect timer.

### Live content and state methods
```cpp
virtual void SetButtonText(const FText& NewText);
virtual void SetButtonStyle(const FButtonStyle* NewStyle);
virtual void SetButtonFont(const FSlateFontInfo& NewFont);
const FName& GetButtonId() const;
const FText& GetButtonText() const;
void SetButtonSelectedState(bool bSelected);
bool IsButtonSelected() const;
```
* **Behavior:** Setters update the corresponding live text, style or font when its Slate child is valid. `GetButtonId` returns the stored ID. `GetButtonText` returns the text block's text or a static empty `FText` if unavailable. Selection setter returns if unchanged; otherwise updates state, adjusts icon visibility and swaps the button style, then executes the selection delegate with the new bool. `IsButtonSelected` returns the internal state.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnClicked` | `FOnClicked()` | Forwarded by the inner `SButton` on click. |
 `OnDoubleClicked` | `FOnClicked()` | Executed by the compound widget for a left-button double-click when bound. |
 `OnPressed`, `OnReleased` | `FSimpleDelegate()` | Forwarded by the inner `SButton` for press/release. |
 `OnHovered`, `OnUnhovered` | `FSimpleDelegate()` | Forwarded by the inner `SButton` for pointer hover transitions. |
 `OnReceivedFocus`, `OnLostFocus` | `FSimpleDelegate()` | Forwarded by the inner `SButton` when keyboard focus changes. |
 `OnSlateButtonDragDetected`, `OnSlateButtonDragEnter`, `OnSlateButtonDragLeave`, `OnSlateButtonDragOver`, `OnSlateButtonDrop` | Slate drag delegates | Forwarded by the inner button for corresponding drag/drop events. |
 `OnSelectedStateChange` | `FOnSelect(bool bIsSelected)` | `SetButtonSelectedState` receives a value different from current selected state. |

## Lifecycle & Usage Notes

Construct through `SNew(SLimenButton)` and retain its shared Slate reference according to normal Slate ownership. `EffectMaterial` is weakly held; an active retainer and valid effect material are required for `StartEffect` to succeed. Effects set `ToggleParameter` to `1.f` and the timer callback resets it to `0.f` after the configured duration.

## Related
* [ULimenButton](limen-widgets-api-ulimen-button.md)
* [Buttons and Tabs](limen-widgets-system-buttons-and-tabs.md)
* [Quick Start: Buttons and Tabs](limen-widgets-quickstart-buttons-and-tabs.md)