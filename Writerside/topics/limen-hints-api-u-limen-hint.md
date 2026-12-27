# ULimenHint

 | |
 :--- | :--- |
 **Module** | `LimenHints` |
 **Header** | `#include "Objects/LimenHint.h"` |
 **Inherits** | `UObject` |
 **Reflection** | `UCLASS(Abstract, Blueprintable, BlueprintType)` |

## Purpose & Role

`ULimenHint` is the abstract base for a single gameplay hint. A derived class provides its title and body through `SetHintText` and can customize setup around showing and hiding the hint through the protected virtual hooks. The base class owns the configured `ULimenHintWidget`, initializes it using the first player controller in its world, and controls whether and when that widget is shown.

Create concrete subclasses for individual hints. A manager or trigger can create and retain those instances, configure their widget class, and initialize them. `ULimenHint` does not choose its own widget class or automatically initialize itself.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnHintDismissed` | `FHintDelegate` | Empty delegate | C++ member (public) | Native multicast event broadcast when a widget that was showing is hidden or removed. See [FHintDelegate](limen-hints-api-f-hint-delegate.md). |
 `HintWidgetInstance` | `TObjectPtr<ULimenHintWidget>` | `nullptr` | `UPROPERTY` (private) | The widget created for this hint; initialized from `HintWidgetClass` and cleared when the widget is released. |
 `HintWidgetClass` | `TSubclassOf<ULimenHintWidget>` | `nullptr` | `UPROPERTY` (private) | Class used by `Initialize` to create the widget. |
 `bIsEnabled` | `bool` | `false` | C++ member (private) | Whether the hint accepts show requests. |
 `bHasTriedToShowHint` | `bool` | `false` | C++ member (private) | Whether `ShowHint` has been called; set before its early-return checks and used to prevent subsequent enable calls from retrying. |
 `bHasBeenVisible` | `bool` | `false` | C++ member (private) | Set after the widget's `ShowWidget` call; returned by `HasEverBeenVisible` and not reset when the widget is hidden. |

## Functions

### `ULimenHint`
```cpp
ULimenHint();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Initializes the hint disabled and marks that no show attempt has occurred.

### `SetHintWidgetClass`
```cpp
void SetHintWidgetClass(const TSubclassOf<ULimenHintWidget>& InClass);
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `InClass` — Widget subclass to instantiate for this hint; the method stores it without validation or loading.
* **Returns:** No value.
* **Behavior:** Stores the class for widget creation by a later `Initialize` call if no widget instance exists. Calling it after a widget has been created does not replace that widget.

### `Initialize`
```cpp
void Initialize();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Returns without action if a widget already exists, the widget class is unset, there is no world, or the world has no first player controller. Otherwise it creates the widget for that controller; if creation succeeds, it calls `PreSetup`, `SetupShowHint`, and `SetupHideHint`, in that order. A failed initialization is not retried automatically.

### `Enable`
```cpp
void Enable();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Does nothing if already enabled. Otherwise marks the hint enabled and calls `ShowHint` only if no show attempt has been recorded yet. Further enables do not retry an unsuccessful first show attempt.

### `Disable`
```cpp
void Disable();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Does nothing if already disabled. Otherwise clears the enabled state and hides the widget without releasing it. `OnHintDismissed` is broadcast only if the widget was showing.

### `HasEverBeenVisible`
```cpp
bool HasEverBeenVisible() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** The value of `bHasBeenVisible`.
* **Behavior:** Reports whether a show operation reached `ShowWidget`. This flag is set after `ShowWidget` and remains true after later hides; it is distinct from `bHasTriedToShowHint`, which records any show attempt.

### `GetHintWidget`
```cpp
ULimenHintWidget* GetHintWidget() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** The associated widget, or `nullptr` if no widget was created or it has been released.
* **Behavior:** Returns the stored widget instance without creating or initializing one.

### `ReleaseWidget`
```cpp
void ReleaseWidget();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** If the widget instance is valid, removes it from its parent and clears the stored reference. It does not broadcast `OnHintDismissed` or reset the hint's enabled/visibility history flags.

### `SetHintText`
```cpp
virtual void SetHintText(FText& OutTitle, FText& OutBody);
```
* **Specifiers:** `C++ only`, `virtual`
* **Parameters:**
  * `OutTitle` — Output title text for the widget.
  * `OutBody` — Output body text for the widget.
* **Returns:** No value.
* **Behavior:** The base implementation leaves both outputs unchanged. A concrete hint overrides it; `ShowHint` calls it immediately before assigning the text to the widget.

### `PreSetup`
```cpp
virtual void PreSetup();
```
* **Specifiers:** `C++ only`, `virtual`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Empty extension hook called once after widget creation and before either of the show/hide setup hooks.

### `SetupShowHint`
```cpp
virtual void SetupShowHint();
```
* **Specifiers:** `C++ only`, `virtual`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Empty extension hook called by `Initialize` after `PreSetup`, for subclass configuration related to showing the hint.

### `SetupHideHint`
```cpp
virtual void SetupHideHint();
```
* **Specifiers:** `C++ only`, `virtual`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Empty extension hook called by `Initialize` after `SetupShowHint`, for subclass configuration related to hiding the hint.

### `ShowHint`
```cpp
void ShowHint();
```
* **Specifiers:** `C++ only`; protected
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Sets the show-attempt flag first. It then returns if the hint is disabled, has no widget, or the widget is already showing. Otherwise it obtains title and body text through `SetHintText`, assigns them to the widget, and calls `ShowWidget`.

### `HideHint`
```cpp
void HideHint();
```
* **Specifiers:** `C++ only`; protected
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Hides the widget and releases the stored widget reference; if it had been showing, broadcasts `OnHintDismissed`. The implementation removes it from its parent through `HideAndRemoveFromParent`.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnHintDismissed` | `FHintDelegate()` | When the internal hide operation finds that the widget was showing before it hides or removes it. Disabling an already-disabled hint, or hiding when no widget exists, does not broadcast. |

## Lifecycle & Usage Notes

Set the widget class before calling `Initialize`. Initialization depends on `GetWorld()` and `GetFirstPlayerController()` being available and does not create a widget in their absence. The manager and trigger configure and initialize their hints during their own lifecycle; a manually created hint must be initialized by its owner. The hint and its widget are ordinary non-replicated local UI state.

`bHasTriedToShowHint` prevents another show attempt after the first `Enable`, even if the attempt could not display a widget. `bHasBeenVisible` is separate and is set only after `ShowWidget` is called; it remains true after hiding or releasing the widget. `ReleaseWidget` removes the widget without firing the dismissal delegate, unlike hiding a widget that was showing.

## Related
* [Hint Lifecycle](limen-hints-system-hint-lifecycle.md)
* [Quick Start: Hint Lifecycle](limen-hints-quickstart-hint-lifecycle.md)
* [ULimenHintWidget API](limen-hints-api-u-limen-hint-widget.md)
* [FHintDelegate API](limen-hints-api-f-hint-delegate.md)