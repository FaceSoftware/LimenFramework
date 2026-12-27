# Display Widgets

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Entry Point** | `ULimenCrosshair`, `ULimenTextLabel`, `ULimenLabel`, `ULimenDraggableWidget` |
 **Dependencies** | `UMG`, `Slate`, `SlateCore`, `InputCore` |

## Overview & Problem Solved

These are small designer-configured controls that avoid one-off Widget Blueprints: a painted crosshair, title/value rows, and content the player can drag. Each is an independent `UWidget`.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenCrosshair`](limen-widgets-api-ulimen-crosshair.md) | Holds [`FCrosshairStyleParameters`](limen-widgets-api-fcrosshair-style-parameters.md) and creates an `SLimenCrosshair`. |
 [`SLimenCrosshair`](limen-widgets-api-slimen-crosshair.md) | Leaf widget that paints four arms and an optional center dot. |
 [`ULimenTextLabel`](limen-widgets-api-ulimen-text-label.md) | Title text and value text side by side, with runtime setters. |
 [`ULimenLabel`](limen-widgets-api-ulimen-label.md) | Title text and a `UUserWidget` value. |
 [`ULimenDraggableWidget`](limen-widgets-api-ulimen-draggable-widget.md) | Brush or user widget that moves with the pointer. |
 [`SMouseDetector`](limen-widgets-api-smouse-detector.md) | Pointer event overlay used by the draggable widget. |
 [`ULimenCenteredScrollBox`](limen-widgets-api-ulimen-centered-scroll-box.md) | Placeholder that builds an empty scroll box. |

## Lifecycle & Data Flow

All of these read their properties in `RebuildWidget`.

### Crosshair

 Parameter | Default | Effect |
 :--- | :--- | :--- |
 `CrosshairColor` | Green | Multiplied by the widget style tint. |
 `CrosshairLength` | `100` | **Total** width and height, and the desired size. |
 `CrosshairGap` | `10` | Distance between the inner ends of opposite arms. |
 `CrosshairThickness` | `8` | Arm thickness and center dot size. |
 `bCenterDot` | `false` | Draws a dot at the center. |
 `CrosshairBrush` | White box | Brush for the four arms. |
 `CenterDotBrush` | White rounded box | Brush for the center dot. |

Each arm is `(CrosshairLength - CrosshairGap) / 2` long. The final color is `CrosshairColor` multiplied by the widget style tint and the brush tint. There are no runtime setters; the Slate widget copies the parameters when it is constructed.

The arms are anchored to the edges of the allotted geometry. The visible gap equals `CrosshairGap` only when the widget is given its desired size.

### Text label

`RebuildWidget` creates two `STextBlock`s in a horizontal box. Both colors default to white.

All setters are `BlueprintCallable`, store the property, and update the live Slate widget when it exists:

 Setter | Updates |
 :--- | :--- |
 `SetLabelTitle`, `SetLabelValue` | Text |
 `SetLabelTitleFont`, `SetLabelValueFont` | Font |
 `SetLabelTitleTextColor`, `SetLabelValueTextColor` | Color |
 `SetLabelTitlePadding`, `SetLabelValuePadding` | Slot padding |

### Widget label

`RebuildWidget` places a value widget beside the title. It instantiates the `LabelValue` class only when no value widget is held; at design time it also replaces an instance whose class no longer matches. A spacer is used when no value widget exists.

 Function | Behavior |
 :--- | :--- |
 `SetLabelTitle`, `SetLabelTitleFont`, `SetLabelTitlePadding` | Stored and applied live. C++ only. |
 `SetLabelValue(UUserWidget*)` | Replaces the displayed widget; `nullptr` shows a spacer. A later rebuild keeps an assigned widget, but recreates the `LabelValue` default after `nullptr`. C++ only. |
 `GetLabelValue()`, `GetLabelValue<T>()` | Returns the current instance. |
 `GetLabelValue(Class)` | `BlueprintCallable`. Returns the instance if `Class` is empty or matches, otherwise `nullptr`. |

The instance is held by a `TStrongObjectPtr` that `ReleaseSlateResources` does not reset.

<!-- TODO: verify in-engine that the strong reference to the value widget, whose outer chain can include the label's widget tree, does not keep the hosting widget from being garbage collected. -->

### Draggable widget

 Property | Purpose |
 :--- | :--- |
 `WidgetType` | `Brush` (default) or `CustomWidget`. |
 `WidgetBrush` | Brush content. Editable in `Brush` mode. |
 `CustomWidget` | User widget class for custom content. Editable in `CustomWidget` mode. |
 `HorizontalAlignment`, `VerticalAlignment` | Content alignment. |

1. `RebuildWidget` creates the content, using `CreateWidgetInstance` for a custom widget, and overlays an `SMouseDetector` on top. A missing or abstract class produces empty content.
2. Mouse down captures the pointer.
3. While the left button is held, each mouse move adds the cursor delta to the render translation.
4. Mouse up releases the capture.

It exposes no delegates or public functions of its own.

## Decoupling & Extension Points

* `ULimenDraggableWidget::MouseDown`, `MouseUp`, and `MouseMove` are protected virtuals.
* `ULimenTextLabel` and `ULimenLabel` setters are virtual.
* `SLimenCrosshair` can be used directly from Slate through its `StyleParams` argument.

## Limitations & Edge Cases

### Crosshair

* A gap larger than the length produces a negative arm size.

### Text label and widget label

* `ULimenLabel` has no title color setting.
* `ULimenLabel` setters are not exposed to Blueprint.

### Draggable widget

* The detector covers the content, so controls inside a custom widget do not receive the pointer.
* Movement is not clamped, saved, or reported. Screen-space deltas are applied directly, so DPI scaling can make the content drift from the cursor.
* Holding the left button while moving onto the widget also moves it.

### Scroll box

`ULimenCenteredScrollBox::RebuildWidget` returns an empty `SScrollBox`. It has no slots, so you cannot add content, and no centering is implemented. Use the engine `UScrollBox`.

## Related

* [Quick Start: Display Widgets](limen-widgets-quickstart-display-widgets.md)
* [Module Overview](limen-widgets-overview.md)
