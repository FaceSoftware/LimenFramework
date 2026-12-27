# SLimenCrosshair

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenCrosshair.h"` |
 **Inherits** | `SLeafWidget` |
 **Reflection** | Plain C++ Slate widget |

## Purpose & Role

`SLimenCrosshair` is the paint-only Slate leaf used to render four crosshair arms and an optional center square. It stores a copy of the supplied `FCrosshairStyleParameters`, computes a square desired size, and paints in local geometry while respecting the parent widget's tint and enabled state.

## Properties

The widget has one private stored `FCrosshairStyleParameters Style`; it exposes no public or protected data members.

## Functions

### `Construct`
```cpp
void Construct(const FArguments& InArgs);
```
* **Specifiers:** Slate construction method
* **Parameters:** `StyleParams` Slate attribute.
* **Behavior:** Reads the attribute's current value and copies it into the widget's `Style` member.

### `ComputeDesiredSize`
```cpp
virtual FVector2D ComputeDesiredSize(float) const override;
```
* **Specifiers:** Slate virtual override
* **Returns:** `FVector2D(CrosshairLength)`, a square based on the configured length. The scale argument is ignored.

### `OnPaint`
```cpp
virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
    const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
    const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
```
* **Specifiers:** Slate virtual override
* **Parameters:** Uses allotted local size, incoming paint tint, parent-enabled state, and layer; `Args` and culling rectangle do not affect its drawing logic.
* **Returns:** `LayerId + 1`.
* **Behavior:** Computes arm length as `(CrosshairLength - CrosshairGap) / 2`, centers the arms in allotted geometry, and paints top, bottom, left, and right rectangles. It uses `CrosshairThickness` for each arm's thickness and the optional center-dot square. Draws are skipped for zero-sized or NaN rectangles; disabled state adds `DisabledEffect`. The configured color is multiplied by the incoming color/opacity tint. Arms use `CrosshairBrush`; the center dot uses `CenterDotBrush`.

## Lifecycle & Usage Notes

This leaf is constructed by `ULimenCrosshair::RebuildWidget`; callers generally configure the UMG wrapper instead of constructing it directly. The style is copied at construction, not held as a live bound attribute.

## Related
* [FCrosshairStyleParameters](limen-widgets-api-fcrosshair-style-parameters.md)
* [ULimenCrosshair](limen-widgets-api-ulimen-crosshair.md)
* [Display Widgets](limen-widgets-system-display-widgets.md)