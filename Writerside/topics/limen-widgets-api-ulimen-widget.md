# ULimenWidget

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Widgets/LimenWidget.h"` |
 **Inherits** | `UUserWidget` |
 **Reflection** | `UCLASS(Abstract, Blueprintable, BlueprintType)` |

## Purpose & Role

`ULimenWidget` is the abstract base for LimenCore user widgets. It adds explicit show/hide transitions, optional UMG animation playback, visibility and completion delegates, and an integer viewport Z-order. It is intended for Blueprint subclasses and other widgets that need consistent lifecycle operations; a derived type may override the virtual show/hide methods to customize how it attaches or hides.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ShowAnimation` | `TObjectPtr<UWidgetAnimation>` | `nullptr` unless bound by the widget tree | `BlueprintReadOnly, Transient, meta=(BindWidgetAnimOptional)` | Optional animation played by `ShowWidget` unless its skip flag is set. |
 `HideAnimation` | `TObjectPtr<UWidgetAnimation>` | `nullptr` unless bound by the widget tree | `BlueprintReadOnly, Category="Animation", Transient, meta=(BindWidgetAnimOptional)` | Optional animation played during hide. |
 `DefaultVisibleState` | `ESlateVisibility` | `Visible` | `EditAnywhere, Category="Animation"` | Slate visibility assigned when showing; constructor applies it initially. |
 `DefaultHiddenState` | `ESlateVisibility` | `Collapsed` | `EditAnywhere, Category="Animation"` | Slate visibility applied after the hide transition. |

The public native delegates are `OnLimenVisibilityChanged(bool bIsVisible)` and `OnLimenAnimationFinished(bool bIsVisible)`; see [Delegates & Events](#delegates--events).

## Functions

### `ULimenWidget`
```cpp
explicit ULimenWidget(const FObjectInitializer& ObjectInitializer);
```
* **Specifiers:** C++ constructor
* **Behavior:** Disables focus, initializes shown/hidden states to `Visible`/`Collapsed`, applies the shown visibility, and sets widget level to `0`.

### `IsWidgetValid<T>`
```cpp
template<typename T> static T* IsWidgetValid(UUserWidget* TestWidget, APlayerController* PlayerController,
    const TSubclassOf<ULimenWidget> WidgetClass, const bool bCreateIfNot);
```
* **Specifiers:** Public inline static C++ template
* **Parameters:** `TestWidget` is reused when valid; `PlayerController` and `WidgetClass` are used only when creating; `bCreateIfNot` controls whether an invalid instance is replaced.
* **Returns:** Cast of the existing or newly created widget, or null if creation is disabled and the supplied instance is invalid. If creation is requested, `check(IsValid(OutWidget))` asserts on a failed `CreateWidget` before the cast.

### `ShowWidget`
```cpp
bool ShowWidget(bool bSkipAnimation = false);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Widgets")`
* **Parameters:** `bSkipAnimation` bypasses `ShowAnimation` when true.
* **Returns:** False if another visibility transition is active or the widget is already showing; otherwise true after starting or completing the show operation.
* **Behavior:** Adds an unattached widget using `ShowWidgetMethod`, sets shown visibility, invokes `WidgetVisible`, broadcasts `OnLimenVisibilityChanged(true)`, then plays the optional show animation or completes immediately.

### `ShowWidget`
```cpp
void ShowWidget(const FLimenWidgetShown& OnWidgetShown);
```
* **Specifiers:** C++ only
* **Parameters:** Native no-argument callback, which may be unbound.
* **Behavior:** Executes immediately when already shown and idle. If an animation is running it returns without retaining the callback. Otherwise stores the callback and begins a normal animated show; if that operation cannot start, it unbinds the callback.

### `GetShowAnimationDuration`
```cpp
float GetShowAnimationDuration() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Widgets")`
* **Returns:** Animation end time, or `0.f` when no show animation is assigned.

### `ForceShowWidget`
```cpp
bool ForceShowWidget(bool bSkipAnimation = false);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Widgets")`
* **Behavior:** Stops and flushes the hide animation, then delegates to `ShowWidget` with the supplied skip flag.

### `HideWidget`
```cpp
bool HideWidget(bool bSkipAnimation = false, bool bForce = false);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Widgets")`
* **Parameters:** `bSkipAnimation` avoids the optional hide animation; `bForce` allows the transition despite another active animation or an already-hidden state.
* **Returns:** True when the hide transition is accepted; false when blocked by the current state.
* **Behavior:** Schedules `HideAnimation` when available and not skipped, calls `WidgetHidden`, and broadcasts `OnLimenVisibilityChanged(false)`. If no animation is scheduled, hide completion is processed immediately; completion calls `HideWidgetMethod` to apply hidden visibility.

### `GetHideAnimationDuration`
```cpp
float GetHideAnimationDuration() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Widgets")`
* **Returns:** Hide animation end time, or `0.f` if absent.

### `ForceHideWidget`
```cpp
bool ForceHideWidget(bool bSkipAnimation = false);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Widgets")`
* **Behavior:** Stops and flushes the show animation, then calls `HideWidget(bSkipAnimation)`; unlike the lower-level hide overload, it does not set `bForce`.

### `HideWidgetWithCallback`
```cpp
void HideWidgetWithCallback(FLimenBlueprintWidgetHidden OnWidgetHidden);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Widgets")`
* **Behavior:** Executes the Blueprint delegate immediately if already hidden and idle. It returns without storing it during an active animation; otherwise stores it until hide completion and clears it if hiding cannot start.

### `HideWidget`
```cpp
void HideWidget(const FLimenWidgetHidden& OnWidgetHidden, bool bForce = false);
```
* **Specifiers:** C++ only
* **Parameters:** Native no-argument completion delegate and optional force flag.
* **Behavior:** Executes immediately if already hidden and idle when not forced. While animating it returns without storing a callback unless forced. Otherwise stores the delegate and begins hiding; the callback is cleared if the transition fails.

### `HideAndRemoveFromParent`
```cpp
virtual void HideAndRemoveFromParent();
```
* **Specifiers:** C++ virtual
* **Behavior:** Removes an unattached widget immediately. If attached, requests a normal hide and removes it from its parent through a weak-pointer callback after hide completion. If a visibility animation is already active, the callback overload returns without retaining the removal callback, so this call does not remove the widget after that animation. <!-- BUG: HideAndRemoveFromParent does not retain its removal callback when a visibility animation is already active. -->

### `ToggleWidgetVisibility`
```cpp
void ToggleWidgetVisibility();
```
* **Specifiers:** C++ only
* **Behavior:** Calls `HideWidget` if `IsShowing()` is true, otherwise calls `ShowWidget`.

### `IsShowing`, `IsHiding`, and `IsAnimating`
```cpp
virtual bool IsShowing() const;
virtual bool IsHiding() const;
bool IsAnimating() const;
```
* **Specifiers:** `IsShowing` and `IsHiding` are Blueprint-callable; `IsAnimating` is C++ only.
* **Returns:** `IsShowing`/`IsHiding` require the widget to be in a parent or viewport and to have exactly the configured shown/hidden state. `IsAnimating` returns the internal transition flag.

### Visibility-state getters and setters
```cpp
ESlateVisibility GetDefaultVisibleState() const;
ESlateVisibility GetDefaultHiddenState() const;
void SetDefaultVisibleState(ESlateVisibility NewDefaultVisibleState);
void SetDefaultHiddenState(ESlateVisibility NewDefaultHiddenState);
```
* **Specifiers:** The two getters are public C++ methods; the two setters are protected C++ methods.
* **Returns:** Getters return the currently configured shown or hidden state.
* **Behavior:** Setters update the stored defaults; they do not themselves change the widget's current visibility.

### Animation flush methods
```cpp
void StopShowAnimationWithFlush();
void StopHideAnimationWithFlush();
void StopAllAnimationsWithFlush();
```
* **Specifiers:** Public C++ only
* **Behavior:** Stop the named animation or all animations, then call `FlushAnimations()` to process pending animation completion. The all-animation variant stops all animations before flushing.

### Lifecycle and extension methods
```cpp
virtual void NativeConstruct() override;
virtual void NativeDestruct() override;
virtual void WidgetVisible();
virtual void WidgetHidden();
void SetWidgetLevel(int32 NewLevel);
uint8 GetWidgetLevel() const;
```
* **Specifiers:** Protected C++ methods; `NativeConstruct` and `NativeDestruct` override UMG lifecycle hooks.
* **Behavior:** Construction replaces this object's visibility delegate binding with the internal state handler. Destruction clears pending callbacks/delegates, stops animations, resets the animation flag, and calls the parent. `WidgetVisible` and `WidgetHidden` are empty subclass hooks. `SetWidgetLevel` stores the viewport Z-order (the header says to call it only in the constructor); `GetWidgetLevel` returns it as `uint8`.

`ShowWidgetMethod` and `HideWidgetMethod` are private virtual implementation hooks: the default show adds the widget to the viewport at `WidgetLevel`, and the default hide applies `DefaultHiddenState`.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnLimenVisibilityChanged` | `FLimenWidgetVisibilityChanged(bool bIsVisible)` | On accepted show/hide. Show broadcasts before show completion; an animated hide broadcasts before it finishes, while an immediate hide processes completion before broadcasting false. |
 `OnLimenAnimationFinished` | `FLimenWidgetVisibilityChanged(bool bIsVisible)` | At show/hide completion; despite the name, immediate non-animated completion also broadcasts it. |
 `FLimenWidgetShown` | `void()` | Optional native callback passed to the callback overload; after show completion or immediately if already shown and idle. |
 `FLimenWidgetHidden` | `void()` | Optional native callback passed to the hide overload; after hide completion or immediately if already hidden and idle. |
 `FLimenBlueprintWidgetHidden` | `void()` | Optional Blueprint delegate passed to `HideWidgetWithCallback`; after hide completion or immediately if already hidden and idle. |

## Lifecycle & Usage Notes

The constructor's visibility defaults are `Visible` and `Collapsed`. Show/hide requests are guarded by a single animation flag; the visibility delegate fires during transition setup and before an asynchronous animation ends. For an immediate hide, the hide-completion handler runs before the false visibility broadcast. Optional animation bindings are transient and supplied by the UMG widget tree. `HideAndRemoveFromParent` waits through the hide flow only when the widget is currently attached.

## Related
* [Widget Lifecycle](limen-widgets-system-widget-lifecycle.md)
* [Quick Start: Widget Lifecycle](limen-widgets-quickstart-widget-lifecycle.md)
* [ULimenBaseHudWidget](limen-widgets-api-ulimen-base-hud-widget.md)