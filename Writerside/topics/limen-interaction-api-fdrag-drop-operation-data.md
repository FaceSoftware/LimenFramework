# FDragDropOperationData

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Widgets/LimenGridInventoryEntryWidget.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FDragDropOperationData` supplies a `ULimenDragDropDecoratorWidget` with the grid cell and inventory associated with a drag. `SLimenGridItem` populates it when a custom decorator widget can be created, allowing that widget to render its own drag presentation.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `GridCell` | `FGridInventoryCell` | Empty cell | `UPROPERTY(BlueprintReadOnly)` | Copy of the grid cell state being dragged. Child pointers inside the copied cell should not be treated as an independent layout. |
 `Inventory` | `TObjectPtr<ULimenGridInventoryComponent>` | Null | `UPROPERTY(BlueprintReadOnly)` | Inventory that owns the dragged cell. |

## Functions

### `FDragDropOperationData`
```cpp
FDragDropOperationData() = default;
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** Default-empty operation data.
* **Behavior:** Leaves the reflected cell and inventory fields default initialized.

## Lifecycle & Usage Notes

The struct is copied into the decorator and is intended as drag-time presentation context. The operation itself keeps the source cell pointer and inventory weak pointer; this data record does not own the source grid layout.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [ULimenDragDropDecoratorWidget](limen-interaction-api-ulimen-drag-drop-decorator-widget.md)
* [FGridEntryDragDropOperation](limen-interaction-api-fgrid-entry-drag-drop-operation.md)