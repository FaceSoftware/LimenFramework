# FInventoryCellUpdate

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/LimenGridInventoryComponent.h"` |
 **Inherits** | None |
 **Reflection** | Plain C++ |

## Purpose & Role

`FInventoryCellUpdate` packages the root coordinate, parent-cell pointer and rotation for an item layout change. Grid-inventory notifications use it internally to verify which root cell was changed and to report old/new locations when moving an item. The type is not a reflected or Blueprint-facing structure.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ItemRootCoordinate` | `FIntVector2` | Default-constructed | Public C++ member | Root grid coordinate affected by the update. |
 `bRotated` | `bool` | Uninitialized by the default constructor | Public C++ member | Whether the item footprint is rotated. |
 `ParentCell` | `const FGridInventoryCell*` | Uninitialized by the default constructor | Public C++ member | Root cell associated with the update; non-owning pointer into the grid's cell storage. |

## Functions

### `FInventoryCellUpdate`
```cpp
FInventoryCellUpdate() = default;
FInventoryCellUpdate(const FIntVector2& InCoord, const FGridInventoryCell* InCell, bool bInRotated = false);
```
* **Specifiers:** C++ constructors
* **Parameters:** `InCoord` — Item root coordinate; `InCell` — Parent cell pointer; `bInRotated` — Rotation state, default false.
* **Returns:** Default update or a value populated with the supplied location/cell/orientation.
* **Behavior:** The populated constructor copies all three fields; it does not own or validate the cell pointer.

## Lifecycle & Usage Notes

`FInventoryCellUpdate()` performs no explicit member assignments; callers should use the populated constructor before consuming the value. `ParentCell` is valid only while its owning grid component retains that cell layout. Treat update values as short-lived notification data and do not cache the pointer across inventory mutation or teardown.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [FGridInventoryCell](limen-interaction-api-fgrid-inventory-cell.md)
* [ULimenGridInventoryComponent](limen-interaction-api-ulimen-grid-inventory-component.md)