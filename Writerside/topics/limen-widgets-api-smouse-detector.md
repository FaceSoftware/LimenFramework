# SMouseDetector

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Slate/SMouseDetector.h"` |
 **Inherits** | `SCompoundWidget` |
 **Reflection** | Plain C++ Slate widget |

## Purpose & Role

`SMouseDetector` is an input-forwarding Slate compound widget. It binds pointer button, movement, double-click, hover, drag/drop, and key events to callbacks supplied at construction, and can opt into keyboard focus. It is used by controls such as the slider and draggable widget as an event surface without adding its own visible content.

## Properties

`FArguments` accepts these events and one focus argument; all callbacks are unbound and `bIsFocusable` is false unless configured.

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnMouseButtonDown`, `OnMouseButtonUp`, `OnMouseMove`, `OnMouseDoubleClick`, `OnMouseDrag` | `FPointerEventHandler` | Unbound | `SLATE_EVENT` | Pointer handlers whose `FReply` is forwarded by the base Slate event path; `OnMouseDrag` is stored for `OnDragDetected`. |
 `OnMouseHover` | `FNoReplyPointerEventHandler` | Unbound | `SLATE_EVENT` | No-reply pointer-enter callback. |
 `OnMouseUnHover` | `FSimpleNoReplyPointerEventHandler` | Unbound | `SLATE_EVENT` | No-reply pointer-leave callback. |
 `OnDragOver`, `OnDrop` | `FDragDropEventHandler(FReply(const FGeometry&, const FDragDropEvent&))` | Unbound | `SLATE_EVENT` | Drag-over and drop handlers. |
 `OnKeyDown` | `FKeyDownEventHandler(FReply(const FGeometry&, const FKeyEvent&))` | Unbound | `SLATE_EVENT` | Key-down handler. |
 `bIsFocusable` | `bool` | `false` | `SLATE_ARGUMENT` | Controls `SupportsKeyboardFocus`. |

## Functions

### `SMouseDetector` and `Construct`
```cpp
SMouseDetector();
void Construct(const FArguments& InArgs);
```
* **Specifiers:** C++ constructor and Slate construction method
* **Behavior:** Constructor defaults focus support to false. `Construct` installs the supplied bound mouse callbacks using the corresponding `SWidget` setters, stores drag/drop/key callbacks, copies the focus flag to both `bCanSupportFocus` and the local member, and creates a fill-aligned empty child slot.

### `OnDragDetected`
```cpp
virtual FReply OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
```
* **Behavior:** Executes the configured drag handler when bound. Returns its reply if handled; otherwise falls back to `SCompoundWidget::OnDragDetected`.

### `OnDragOver`
```cpp
virtual FReply OnDragOver(const FGeometry& MyGeometry, const FDragDropEvent& MouseEvent) override;
```
* **Behavior:** Executes the configured drag-over handler when bound and falls back to the base `OnDragOver` if the result is unhandled.

### `OnDrop`
```cpp
virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
```
* **Behavior:** Executes the configured drop handler when bound. If unhandled or unbound, the current implementation calls `SCompoundWidget::OnDragOver` instead of `SCompoundWidget::OnDrop`. <!-- BUG: Unhandled SMouseDetector drop events fall back to the base drag-over handler, not the base drop handler. -->

### `OnKeyDown`
```cpp
virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
```
* **Behavior:** Executes the configured key-down handler and returns a handled reply; if unhandled or unbound, calls the base key-down implementation.

### `SupportsKeyboardFocus`
```cpp
virtual bool SupportsKeyboardFocus() const override;
```
* **Returns:** The focus flag copied from `FArguments` during construction.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnMouseButtonDown`, `OnMouseButtonUp`, `OnMouseMove`, `OnMouseDoubleClick` | `FPointerEventHandler(FReply(const FGeometry&, const FPointerEvent&))` | Installed on the widget when the corresponding callback is bound; Slate invokes them for pointer down/up/move/double-click. |
 `OnMouseHover` | `FNoReplyPointerEventHandler(void(const FGeometry&, const FPointerEvent&))` | Pointer enters the detector. |
 `OnMouseUnHover` | `FSimpleNoReplyPointerEventHandler(void(const FPointerEvent&))` | Pointer leaves the detector. |
 `OnMouseDrag` | `FPointerEventHandler(FReply(const FGeometry&, const FPointerEvent&))` | Used by `OnDragDetected`; unhandled replies fall through to the base implementation. |
 `OnDragOver` | `FDragDropEventHandler(FReply(const FGeometry&, const FDragDropEvent&))` | Drag-over event; an unhandled result falls through to base `OnDragOver`. |
 `OnDrop` | `FDragDropEventHandler(FReply(const FGeometry&, const FDragDropEvent&))` | Drop event; an unhandled result currently falls through to base `OnDragOver`, not base `OnDrop`. |
 `OnKeyDown` | `FKeyDownEventHandler(FReply(const FGeometry&, const FKeyEvent&))` | Key down; unhandled replies fall through to base `OnKeyDown`. |

## Lifecycle & Usage Notes

Bind handlers in the Slate argument list before constructing the widget. Drag/drop/key handlers are explicitly invoked by overrides and fall through to the base implementation when they return unhandled. Mouse callbacks are installed on the widget through Slate's setters. The widget contains no custom UObject state and does not own external callback targets.

## Related
* [SLimenSlider](limen-widgets-api-slimen-slider.md)
* [ULimenDraggableWidget](limen-widgets-api-ulimen-draggable-widget.md)
* [Display Widgets](limen-widgets-system-display-widgets.md)