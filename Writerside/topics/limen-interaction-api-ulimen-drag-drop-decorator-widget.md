# ULimenDragDropDecoratorWidget

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Widgets/LimenGridInventoryEntryWidget.h"` |
 **Inherits** | `ULimenWidget` |
 **Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`ULimenDragDropDecoratorWidget` is an abstract UMG visual used as the Slate drag-and-drop decorator for a grid item. It stores an `FDragDropOperationData` snapshot and invokes a Blueprint-native event when that data is assigned. Subclasses define how the dragged item/cell appears under the cursor.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OperationData` | `FDragDropOperationData` | Default-empty operation data | `UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess=true))` | Cell and inventory context currently shown by the decorator; Blueprint-readable despite private C++ access. |

## Functions

### `SetOperationData`
```cpp
virtual void SetOperationData(const FDragDropOperationData& InData);
```
* **Specifiers:** C++ virtual
* **Parameters:** `InData` — Dragged cell and inventory snapshot.
* **Returns:** Nothing.
* **Behavior:** Copies `InData` into `OperationData` and calls `OperationDataSet` with the value.

### `GetOperationData`
```cpp
const FDragDropOperationData& GetOperationData() const;
```
* **Specifiers:** Protected C++ only
* **Parameters:** None.
* **Returns:** Const reference to the stored operation data.
* **Behavior:** Returns the last assigned value without copying.

### `OperationDataSet`
```cpp
UFUNCTION(BlueprintNativeEvent)
void OperationDataSet(const FDragDropOperationData& InData);
virtual void OperationDataSet_Implementation(const FDragDropOperationData& InData);
```
* **Specifiers:** Protected BlueprintNativeEvent and native implementation
* **Parameters:** `InData` — Value just stored by the setter.
* **Returns:** Nothing.
* **Behavior:** Default native implementation is empty; override it to populate the decorator's visuals.

## Lifecycle & Usage Notes

The decorator is only supplied when the grid inventory widget is configured with a valid decorator class and the Slate item drag can construct it. The data value carries runtime grid context; it is not a persistent representation of the source inventory.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [Grid Inventory Quick Start](limen-interaction-quickstart-grid-inventory.md)
* [FDragDropOperationData](limen-interaction-api-fdrag-drop-operation-data.md)
* [FGridEntryDragDropOperation](limen-interaction-api-fgrid-entry-drag-drop-operation.md)