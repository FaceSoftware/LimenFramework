# FItemGridCellWidgetData

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Widgets/LimenGridInventoryEntryWidget.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FItemGridCellWidgetData` is the Blueprint-readable snapshot supplied to a `ULimenGridItemWidget`. It contains the stack count, item interface array, owning grid component and rotation state for the cell root that the widget represents.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `StackNumber` | `int32` | `INDEX_NONE` | `UPROPERTY(BlueprintReadOnly)` | Number of item interfaces in this cell stack when populated by the Slate view. |
 `Items` | `TArray<TScriptInterface<ILimenInventoryItem>>` | Empty | `UPROPERTY(BlueprintReadOnly)` | Item interfaces in the cell stack. |
 `Inventory` | `TObjectPtr<ULimenGridInventoryComponent>` | Null | `UPROPERTY(BlueprintReadOnly)` | Inventory owning the represented cell. |
 `bIsRotated` | `bool` | `false` | `UPROPERTY(BlueprintReadOnly)` | Whether the cell's item footprint is rotated. |

## Functions

### `FItemGridCellWidgetData`
```cpp
FItemGridCellWidgetData();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** Empty widget data.
* **Behavior:** Initializes stack count to `INDEX_NONE`, inventory to null and rotation to false; the item array remains empty.

## Lifecycle & Usage Notes

`SLimenGridItem` creates a fresh value from the represented grid cell and passes it through `ULimenGridItemWidget::SetCellData`. Treat the inventory pointer and item interfaces as references to runtime objects, not a persistent save format.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [ULimenGridItemWidget](limen-interaction-api-ulimen-grid-item-widget.md)
* [SLimenGridItem](limen-interaction-api-slimen-grid-item.md)