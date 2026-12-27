# ULimenDraggableWidget

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenDraggableWidget.h"` |
 **Inherits** | `UWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenDraggableWidget` displays either a configured brush or an instance of a `UUserWidget`, then overlays an `SMouseDetector` that captures pointer input and changes this UMG widget's render translation while dragging. It is a lightweight drag surface, not a UMG drag/drop operation: it does not create a drag-drop payload or constrain the translation to a parent layout.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `WidgetType` | `EDraggableWidgetType` | Not explicitly initialized here | `EditAnywhere, Category="Draggable Widget"` | Selects brush or custom-widget presentation. `Brush` renders `WidgetBrush`; `CustomWidget` constructs the class in `CustomWidget`. |
 `CustomWidget` | `TSubclassOf<UUserWidget>` | Not explicitly initialized here | `EditAnywhere, Category="Draggable Widget", meta=(EditCondition="WidgetType==EDraggableWidgetType::CustomWidget")` | Class instantiated when `WidgetType` is `CustomWidget`; the editor condition exposes this class setting for that mode. |
 `WidgetBrush` | `FSlateBrush` | Not explicitly initialized here | `EditAnywhere, Category="Draggable Widget", meta=(EditCondition="WidgetType==EDraggableWidgetType::Brush")` | Image rendered in brush mode. |
 `HorizontalAlignment` | `TEnumAsByte<EHorizontalAlignment>` | Not explicitly initialized here | `EditAnywhere, Category="Draggable Widget"` | Alignment of the displayed content in the overlay. |
 `VerticalAlignment` | `TEnumAsByte<EVerticalAlignment>` | Not explicitly initialized here | `EditAnywhere, Category="Draggable Widget"` | Vertical alignment of the displayed content in the overlay. |

[`EDraggableWidgetType`](limen-widgets-api-edraggable-widget-type.md) is a `UENUM()` enum (not marked `BlueprintType`) with values `Brush` and `CustomWidget`.

## Functions

### `RebuildWidget`
```cpp
virtual TSharedRef<SWidget> RebuildWidget() override;
```
* **Specifiers:** Protected UMG override
* **Behavior:** Resets any previous strong content reference, builds an `SImage` for brush mode or, when a non-abstract class is configured, creates a `UUserWidget` instance and uses its Slate representation. If instance creation returns null, the overlay retains the null-widget placeholder. It then overlays an `SMouseDetector` bound to this object's mouse handlers.

### `ReleaseSlateResources`
```cpp
virtual void ReleaseSlateResources(bool bReleaseChildren) override;
```
* **Specifiers:** Protected UMG override
* **Behavior:** Calls the parent and resets the strong custom-widget instance and Slate mouse detector.

### `MouseDown`
```cpp
virtual FReply MouseDown(const FGeometry& InGeometry, const FPointerEvent& MouseEvent);
```
* **Specifiers:** Protected C++ handler
* **Behavior:** Captures mouse on the detector and starts drag detection for the event's effecting button; returns handled.

### `MouseUp`
```cpp
virtual FReply MouseUp(const FGeometry& InGeometry, const FPointerEvent& MouseEvent);
```
* **Specifiers:** Protected C++ handler
* **Behavior:** Releases mouse capture and returns handled.

### `MouseMove`
```cpp
virtual FReply MouseMove(const FGeometry& InGeometry, const FPointerEvent& MouseEvent);
```
* **Specifiers:** Protected C++ handler
* **Behavior:** While the left mouse button is down, adds cursor delta to the widget's current render-transform translation and returns handled; otherwise returns unhandled.

## Lifecycle & Usage Notes

The custom child is created transiently as a child of this widget and held in a `TStrongObjectPtr` until Slate resources are released. For a custom-widget mode, assign a valid class before rebuilding. The drag handler uses cursor delta directly, so movement is in Slate render-transform space and has no bounds or snapping behavior.

## Related
* [Display Widgets](limen-widgets-system-display-widgets.md)
* [Quick Start: Display Widgets](limen-widgets-quickstart-display-widgets.md)
* [SMouseDetector](limen-widgets-api-smouse-detector.md)
* [EDraggableWidgetType](limen-widgets-api-edraggable-widget-type.md)