# ULimenButton

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/Buttons/LimenButton.h"` |
 **Inherits** | `UWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenButton` is a UMG wrapper around `SLimenButton`. Its editable properties configure label presentation, normal/selected style, optional icon, keyboard focus, and retainer-based material effects. It exposes dynamic multicast events for click, double-click, hover, and selection, forwarding each through callbacks bound during Slate reconstruction.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnButtonClickedEvent` | `FButtonDelegate` | — | `BlueprintAssignable` | Broadcast from the Slate click callback. |
 `OnButtonDoubleClickedEvent` | `FButtonDelegate` | — | `BlueprintAssignable` | Broadcast from the Slate double-click callback. |
 `OnButtonHoveredEvent` | `FButtonDelegate` | — | `BlueprintAssignable` | Broadcast when Slate reports pointer entry. |
 `OnButtonUnhoveredEvent` | `FButtonDelegate` | — | `BlueprintAssignable` | Broadcast when Slate reports pointer exit. |
 `OnButtonSelected` | `FButtonDelegate` | — | `BlueprintAssignable` | Broadcast by the Slate selection-change callback when the button becomes selected. |
 `OnButtonUnselected` | `FButtonDelegate` | — | `BlueprintAssignable` | Broadcast by the Slate selection-change callback when the button becomes unselected. |
 `ButtonStyle` | `FButtonStyle` | Engine struct default; not overridden in constructor | `EditAnywhere, BlueprintReadOnly, Category="Button"` | Normal-state Slate style. |
 `ButtonSelectedStyle` | `FButtonStyle` | Engine struct default; not overridden in constructor | `EditAnywhere, BlueprintReadOnly, Category="Button"` | Selected-state Slate style. |
 `bIsFocusable` | `bool` | `true` | `EditAnywhere, BlueprintReadOnly, Category="Button"` | Enables keyboard focus when Slate is constructed. `SetIsFocusable` does not update an already-built Slate control. |
 `ButtonId` | `FName` | Not explicitly initialized here | `EditAnywhere, BlueprintReadOnly, Category="Button"` | Stable ID returned by `GetButtonId`. |
 `bUseIcon` | `bool` | Not explicitly initialized here | `EditAnywhere, BlueprintReadOnly, Category="Button|Icon"` | Adds the icon image to the content when true. |
 `bOnlyShowIconOnHoverOrSelected` | `bool` | Not explicitly initialized here | `EditAnywhere, BlueprintReadOnly, Category="Button|Icon", meta=(EditCondition="bUseIcon")` | Hides the icon except during pointer hover or selected state. |
 `IconBrush` | `FSlateBrush` | Not explicitly initialized here | `EditAnywhere, BlueprintReadOnly, Category="Button|Icon", meta=(EditCondition="bUseIcon")` | Brush drawn for the optional icon. |
 `IconMargin` | `FMargin` | Not explicitly initialized here | `EditAnywhere, BlueprintReadOnly, Category="Button|Icon", meta=(EditCondition="bUseIcon")` | Padding around the icon. |
 `Text` | `FText` | `"ButtonText"` | `EditAnywhere, BlueprintReadOnly, Category="Button|Text"` | Button label. |
 `TextHorizontalAlignment` | `TEnumAsByte<EHorizontalAlignment>` | `HAlign_Center` | `EditAnywhere, BlueprintReadOnly, Category="Button|Text"` | Horizontal label alignment. |
 `TextVerticalAlignment` | `TEnumAsByte<EVerticalAlignment>` | `VAlign_Center` | `EditAnywhere, BlueprintReadOnly, Category="Button|Text"` | Vertical label alignment. |
 `Font` | `FSlateFontInfo` | Not explicitly initialized here | `EditAnywhere, BlueprintReadOnly, Category="Button|Text"` | Label font. |
 `TextColor` | `FSlateColor` | White | `EditAnywhere, BlueprintReadOnly, Category="Button|Text"` | Label color and opacity. |
 `TextMargin` | `FMargin` | Not explicitly initialized here | `EditAnywhere, BlueprintReadOnly, Category="Button|Text"` | Padding around the label. |
 `TextJustification` | `TEnumAsByte<ETextJustify::Type>` | `Center` | `EditAnywhere, BlueprintReadOnly, Category="Button|Text"` | Label text justification. |
 `bUseEffectOnHover` | `bool` | Not explicitly initialized here | `EditAnywhere, BlueprintReadOnly, Category="Button|VFX"` | Enables a timed retainer material effect on pointer entry. |
 `bUseEffectOnClick` | `bool` | Not explicitly initialized here | `EditAnywhere, BlueprintReadOnly, Category="Button|VFX"` | Enables a timed retainer material effect on click. |
 `TextureParameter` | `FName` | Not explicitly initialized here | `EditAnywhere, BlueprintReadOnly, Category="Button|VFX", meta=(EditCondition="bUseEffectOnHover || bUseEffectOnClick")` | Texture parameter name passed to the retainer. |
 `ToggleParameter` | `FName` | Not explicitly initialized here | `EditAnywhere, BlueprintReadOnly, Category="Button|VFX", meta=(EditCondition="bUseEffectOnHover || bUseEffectOnClick")` | Scalar parameter set to `1` when an effect starts and `0` when it ends. |
 `EffectMaterial` | `TWeakObjectPtr<UMaterialInterface>` | Not explicitly initialized here | `EditAnywhere, BlueprintReadOnly, Category="Button|VFX", meta=(EditCondition="bUseEffectOnHover || bUseEffectOnClick")` | Material installed on the retainer; weakly referenced. |
 `EffectDurationSeconds` | `float` | `0` in the Slate button; UMG property not explicitly initialized | `EditAnywhere, BlueprintReadOnly, Category="Button|VFX", meta=(EditCondition="bUseEffectOnHover || bUseEffectOnClick")` | Active timer duration for an effect. |

## Functions

### `ULimenButton`
```cpp
ULimenButton();
```
* **Specifiers:** C++ constructor
* **Behavior:** Sets keyboard focus enabled, label to `ButtonText`, label color white, centered horizontal/vertical alignment, and centered text justification.

### `ReleaseSlateResources`
```cpp
virtual void ReleaseSlateResources(bool bReleaseChildren) override;
```
* **Specifiers:** Public UMG lifecycle override
* **Behavior:** Calls the parent implementation and resets the shared `SLimenButton` pointer.

### `SetIsFocusable`
```cpp
virtual void SetIsFocusable(bool bInIsFocusable);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Behavior:** Updates the stored UMG property. It does not propagate the new value to an existing Slate button; the property is used when `RebuildWidget` constructs one.

### `SetButtonText`
```cpp
virtual void SetButtonText(const FText& NewText);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Behavior:** Stores the text and updates the live Slate label when built.

### `SetButtonStyle`
```cpp
virtual void SetButtonStyle(const FButtonStyle& NewStyle);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Behavior:** Copies the normal style and applies it to the live Slate button.

### `SetButtonNormalBrush`
```cpp
virtual void SetButtonNormalBrush(const FSlateBrush& NewBrush);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Behavior:** Replaces `ButtonStyle.Normal`, then reapplies the complete normal style if Slate exists.

### `SetButtonFont`
```cpp
virtual void SetButtonFont(const FSlateFontInfo& NewFont);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Behavior:** Stores the font and updates the live Slate text block when built.

### `GetButtonId`
```cpp
const FName& GetButtonId() const &;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Returns:** Slate's ID while constructed; otherwise the UMG `ButtonId` property.

### `GetButtonText`
```cpp
const FText& GetButtonText() const &;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Returns:** Reference to the current Slate text. The implementation uses `check(Button.IsValid())`, so it must not be called before construction or after Slate resources are released.

### `SetButtonSelectedState` and `IsButtonSelected`
```cpp
void SetButtonSelectedState(bool bSelected);
bool IsButtonSelected() const;
```
* **Specifiers:** Both are `UFUNCTION(BlueprintCallable)`
* **Behavior:** The setter forwards to Slate only if constructed. The getter returns false when Slate is not valid, otherwise returns its selected state.

### `RebuildWidget`
```cpp
virtual TSharedRef<SWidget> RebuildWidget() override;
```
* **Specifiers:** Protected UMG override
* **Behavior:** Creates `SLimenButton`, binds click, double-click, hover, and unhover events to this UObject, binds its selection-change callback to broadcast the selected or unselected UMG delegate, and passes button styles, focus, text, icon, effect, and ID settings.

### Click and hover handlers
```cpp
virtual FReply OnClicked();
virtual FReply OnDoubleClicked();
virtual void OnHovered();
virtual void OnUnhovered();
```
* **Specifiers:** Protected C++ virtual handlers
* **Behavior:** Click and double-click broadcast their corresponding delegate with `this` and return `FReply::Handled()`. Hover and unhover broadcast their corresponding delegate with `this`.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnButtonClickedEvent` | `FButtonDelegate(ULimenButton* Button)` | On Slate button click. |
 `OnButtonDoubleClickedEvent` | `FButtonDelegate(ULimenButton* Button)` | On handled left-button double-click from Slate. |
 `OnButtonHoveredEvent` | `FButtonDelegate(ULimenButton* Button)` | When the pointer enters the Slate button. |
 `OnButtonUnhoveredEvent` | `FButtonDelegate(ULimenButton* Button)` | When the pointer leaves the Slate button. |
 `OnButtonSelected` | `FButtonDelegate(ULimenButton* Button)` | When `SLimenButton` changes to selected state. |
 `OnButtonUnselected` | `FButtonDelegate(ULimenButton* Button)` | When `SLimenButton` changes to unselected state. |

## Lifecycle & Usage Notes

Set designer properties before constructing the Slate widget when possible. Most appearance setters update both the stored UMG value and live Slate state, but `SetIsFocusable` only changes the stored property. `GetButtonText` requires a live Slate button. Selection state changes update the Slate style and broadcast the corresponding UMG selection delegate.

## Related
* [SLimenButton](limen-widgets-api-slimen-button.md)
* [Buttons and Tabs](limen-widgets-system-buttons-and-tabs.md)
* [Quick Start: Buttons and Tabs](limen-widgets-quickstart-buttons-and-tabs.md)