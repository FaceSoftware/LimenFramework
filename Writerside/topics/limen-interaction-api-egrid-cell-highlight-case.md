# EGridCellHighlightCase

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Widgets/LimenGridInventoryEntryWidget.h"` |
 **Inherits** | None |
 **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

`EGridCellHighlightCase` describes the placement-preview appearance requested from a `ULimenGridCellWidget`. The Slate grid view sets a valid or invalid value on cells covered by a drag operation and resets them to `None` when the preview ends.

## Properties

 Name | Value | Description |
 :--- | :--- | :--- |
 `None` | `0` | No placement feedback highlight. |
 `InvalidPlacement` | `1` | The dragged footprint cannot be placed at this cell. |
 `ValidPlacement` | `2` | The dragged footprint can be placed at this cell. |

## Functions

No functions are declared.

## Lifecycle & Usage Notes

The enum is reflected for Blueprint use. `ULimenGridCellWidget::SetPlacementHighlightCase` stores the current value and calls its Blueprint-native change event.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [Grid Inventory Quick Start](limen-interaction-quickstart-grid-inventory.md)
* [ULimenGridCellWidget](limen-interaction-api-ulimen-grid-cell-widget.md)