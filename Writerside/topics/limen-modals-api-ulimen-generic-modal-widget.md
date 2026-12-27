# ULimenGenericModalWidget

 | |
 :--- | :--- |
 **Module** | `LimenModals` |
 **Header** | `#include "UMG/LimenGenericModalWidget.h"` |
 **Inherits** | `ULimenWidget` |
 **Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`ULimenGenericModalWidget` is the abstract base for the concrete widgets assigned to the confirmation, consent, and timed slots in modal developer settings. The subsystem supplies a `FModalParams` value when it creates a widget; this base stores the value, invokes a native virtual hook, and then invokes a Blueprint implementable event so the concrete presentation can update its title and content.

The base also defines a native multicast response delegate and a protected dismissal helper for subclasses to report the user's choice. The helper broadcasts the response and then hides the widget. The native `ModalParamsUpdated` hook is empty by default; subclasses can override it, or implement `K2_ModalParamsUpdated` in a Blueprint.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ModalParams` | `FModalParams` | Default-constructed (`Title` is `ModalTitle`; `Content` is `ModalContent`) | `BlueprintReadOnly` | Protected storage for the most recently supplied parameters. `SetParams` assigns this value before invoking the native and Blueprint update hooks. |

## Functions

### `ULimenGenericModalWidget`

```cpp
explicit ULimenGenericModalWidget(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor
* **Parameters:**
  * `InObjectInitializer` — Unreal object initializer passed to the parent widget constructor; defaults to `FObjectInitializer::Get()`.
* **Returns:** A newly constructed widget.
* **Behavior:** Calls the parent constructor, sets widget level to `20`, sets the default visible state to `ESlateVisibility::Visible`, sets the default hidden state to `ESlateVisibility::Collapsed`, and applies the default visible state immediately.

### `SetParams`

```cpp
void SetParams(const FModalParams& InParams);
```
* **Specifiers:** C++ only
* **Parameters:**
  * `InParams` — The title and content that the modal should present.
* **Returns:** Nothing.
* **Behavior:** Copies the supplied value into `ModalParams`, calls the virtual `ModalParamsUpdated` hook with the stored parameters, then invokes the `K2_ModalParamsUpdated` Blueprint event with the same value. The native hook runs first.

### `ModalDismissed`

```cpp
void ModalDismissed(const bool bAccepted);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Modals", meta=(BlueprintProtected="true"))`
* **Parameters:**
  * `bAccepted` — The decision to include in the response broadcast.
* **Returns:** Nothing.
* **Behavior:** Broadcasts `OnModalResponseReceived` with `this` and the supplied decision, then calls `HideWidget()`. There is no built-in once-only guard, so each invocation broadcasts and hides again.

### `ModalParamsUpdated`

```cpp
virtual void ModalParamsUpdated(const FModalParams& InModalParams);
```
* **Specifiers:** C++ virtual hook; protected
* **Parameters:**
  * `InModalParams` — The current parameters after `SetParams` stores them.
* **Returns:** Nothing.
* **Behavior:** The base implementation is empty. A C++ subclass may override it to update native UI; the widget also calls `K2_ModalParamsUpdated` after this hook so a Blueprint subclass can update its UI.

### `K2_ModalParamsUpdated`

```cpp
void K2_ModalParamsUpdated(const FModalParams& InModalParams);
```
* **Specifiers:** `UFUNCTION(BlueprintImplementableEvent, Category="Limen|Modals", meta=(DisplayName="Modal Params Updated"))`; protected
* **Parameters:**
  * `InModalParams` — The current parameters after `SetParams` stores them and calls the native hook.
* **Returns:** Nothing.
* **Behavior:** Blueprint extension event invoked by `SetParams` after `ModalParamsUpdated`. Implement it in a Blueprint subclass to copy the title and content into widget controls.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnModalResponseReceived` (`FModalDelegate`) | `void(ULimenGenericModalWidget* ModalWidget, bool bAccepted)` | Broadcast by the protected `ModalDismissed` helper on each invocation, before the widget is hidden. |

## Lifecycle & Usage Notes

The subsystem creates the widget, calls `SetParams`, and then calls `ShowWidget()`. `SetParams` invokes the native hook before the Blueprint event, allowing either extension point to initialize content before the widget is shown. The widget constructor configures the base widget's level and visibility defaults; it immediately applies the visible state.

The class is marked abstract, so configure a concrete C++ or Widget Blueprint subclass rather than this base class. The response delegate is a native multicast delegate; listeners receive the decision while the widget is still displayed, after which `ModalDismissed` calls the inherited `HideWidget()` method.

## Related
* [Parent System](limen-modals-system-modal-dialogs.md)
* [Quick Start](limen-modals-quickstart-modal-dialogs.md)