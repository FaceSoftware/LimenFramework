# ULimenGridItemWidget

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Widgets/LimenGridInventoryEntryWidget.h"` |
 **Inherits** | `ULimenWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenGridItemWidget` is a UMG base for rendering the item stack represented by a grid root cell. It retains an `FItemGridCellWidgetData` value and calls a Blueprint-native event whenever the Slate item widget supplies new data. Blueprint subclasses use that hook to refresh item imagery, stack counts and orientation.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `CellData` | `FItemGridCellWidgetData` | Default data (`StackNumber=INDEX_NONE`, empty items, null inventory, not rotated) | `UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess=true))` | Latest cell/stack snapshot, readable in Blueprint despite private C++ access. |

## Functions

### `SetCellData`
```cpp
virtual void SetCellData(const FItemGridCellWidgetData& InData);
```
* **Specifiers:** C++ virtual
* **Parameters:** `InData` — New grid-cell data snapshot.
* **Returns:** Nothing.
* **Behavior:** Copies the input to `CellData` and calls the `CellDataSet` event with the same value.

### `GetCellData`
```cpp
const FItemGridCellWidgetData& GetCellData() const;
```
* **Specifiers:** Protected C++ only
* **Parameters:** None.
* **Returns:** Const reference to the stored data.
* **Behavior:** Reads the current widget snapshot without copying.

### `CellDataSet`
```cpp
UFUNCTION(BlueprintNativeEvent)
void CellDataSet(const FItemGridCellWidgetData& InData);
virtual void CellDataSet_Implementation(const FItemGridCellWidgetData& InData);
```
* **Specifiers:** Protected BlueprintNativeEvent and native implementation
* **Parameters:** `InData` — Value just stored by `SetCellData`.
* **Returns:** Nothing.
* **Behavior:** The default native implementation is empty. Override it in Blueprint or C++ to update visuals.

## Lifecycle & Usage Notes

`SLimenGridItem` populates `StackNumber`, `Items`, `Inventory` and `bIsRotated` from the represented cell before calling the setter. `FItemGridCellWidgetData::Items` is a copied interface array, while the contained UObject references remain runtime references.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [FItemGridCellWidgetData](limen-interaction-api-fitem-grid-cell-widget-data.md)
* [SLimenGridItem](limen-interaction-api-slimen-grid-item.md)