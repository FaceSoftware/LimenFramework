# ULimenCrosshair

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenCrosshair.h"` |
 **Inherits** | `UWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenCrosshair` exposes a crosshair configuration to the UMG designer and builds the actual drawing as a `SLimenCrosshair` leaf. The wrapper passes the complete `FCrosshairStyleParameters` value, including its brushes, to Slate; it does not construct its declared `SImage` members.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `CrosshairStyleParameters` | `FCrosshairStyleParameters` | Struct defaults: green, length `100`, gap `10`, thickness `8`, center dot off | `EditAnywhere, Category="Crosshair"` | Complete style configuration, including both brushes, copied into the Slate crosshair during `RebuildWidget`. |

## Functions

### `ULimenCrosshair`
```cpp
ULimenCrosshair();
```
* **Specifiers:** C++ constructor
* **Behavior:** Has an empty body; member initialization comes from the struct defaults.

### `RebuildWidget`
```cpp
virtual TSharedRef<SWidget> RebuildWidget() override;
```
* **Specifiers:** Protected UMG override
* **Behavior:** Returns `SNew(SLimenCrosshair).StyleParams(CrosshairStyleParameters)`, passing the full style struct, including its brush members, by value.

## Lifecycle & Usage Notes

Set the style in the UMG designer before Slate construction. To update the rendered style after a change, the widget must be rebuilt; the Slate widget receives a value copy at creation.

## Related
* [FCrosshairStyleParameters](limen-widgets-api-fcrosshair-style-parameters.md)
* [SLimenCrosshair](limen-widgets-api-slimen-crosshair.md)
* [Display Widgets](limen-widgets-system-display-widgets.md)