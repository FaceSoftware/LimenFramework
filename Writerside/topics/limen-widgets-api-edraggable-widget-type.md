# EDraggableWidgetType

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenDraggableWidget.h"` |
 **Inherits** | `uint8` |
 **Reflection** | `UENUM()` |

## Purpose & Role

`EDraggableWidgetType` selects the content presentation used by `ULimenDraggableWidget`. Choose `Brush` to render its configured `FSlateBrush`, or `CustomWidget` to instantiate the configured `UUserWidget` class. The enum is reflected with `UENUM()` but is not marked `BlueprintType`.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Brush` | `EDraggableWidgetType` | `0` | Enumerator | Renders `ULimenDraggableWidget::WidgetBrush`. |
 `CustomWidget` | `EDraggableWidgetType` | `1` | Enumerator | Creates the selected `ULimenDraggableWidget::CustomWidget` class when available. |

## Functions

This enum declares no functions.

## Lifecycle & Usage Notes

The selected value is read during `ULimenDraggableWidget::RebuildWidget`; changing it after construction requires the widget to rebuild its Slate representation to switch content mode.

## Related
* [ULimenDraggableWidget](limen-widgets-api-ulimen-draggable-widget.md)
* [Display Widgets](limen-widgets-system-display-widgets.md)