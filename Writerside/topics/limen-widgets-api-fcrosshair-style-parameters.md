# FCrosshairStyleParameters

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenCrosshair.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FCrosshairStyleParameters` is the editable configuration passed from the UMG crosshair wrapper to its Slate leaf widget. It defines crosshair tint, arm length, center gap and thickness, and whether a center dot should be drawn; its two brush members are also initialized with default Slate brush settings.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `CrosshairColor` | `FLinearColor` | `FColor::Green` | `EditAnywhere, Category="Parameters"` | Tint multiplied by Slate's parent color/opacity during paint. |
 `CrosshairLength` | `float` | `100.0f` | `EditAnywhere, Category="Parameters"` | Desired square width and height; also used to derive each arm's visible length. |
 `CrosshairGap` | `float` | `10.0f` | `EditAnywhere, Category="Parameters"` | Distance subtracted from total length to derive the exposed arm lengths. |
 `CrosshairThickness` | `float` | `8.0f` | `EditAnywhere, Category="Parameters"` | Width/height of each arm and center-dot square. |
 `bCenterDot` | `bool` | `false` | `EditAnywhere, Category="Parameters"` | Enables the center square in `SLimenCrosshair::OnPaint`. |
 `CrosshairBrush` | `FSlateBrush` | Box draw, no image, `1x1` size, tile both directions, white tint | `EditAnywhere, Category="Parameters"` | Brush used to paint each crosshair arm. |
 `CenterDotBrush` | `FSlateBrush` | Rounded box, half-height rounding, brush transparency enabled, no image, `1x1`, tile both, white tint | `EditAnywhere, Category="Parameters", meta=(EditCondition="bCenterDot", EditConditionHides="true")` | Brush used to paint the optional center dot. |

## Functions

### `FCrosshairStyleParameters`
```cpp
FCrosshairStyleParameters();
```
* **Specifiers:** C++ constructor
* **Behavior:** Assigns the parameter defaults shown above and configures the crosshair and center-dot brush members.

## Lifecycle & Usage Notes

`ULimenCrosshair::RebuildWidget` passes the complete style struct by value to `SLimenCrosshair`, including both brushes. The Slate paint implementation uses `CrosshairBrush` for the arms and `CenterDotBrush` for the center dot.

## Related
* [ULimenCrosshair](limen-widgets-api-ulimen-crosshair.md)
* [SLimenCrosshair](limen-widgets-api-slimen-crosshair.md)
* [Display Widgets](limen-widgets-system-display-widgets.md)