# SLimenGridCell

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Widgets/LimenGridInventoryEntryWidget.h"` |
 **Inherits** | `SCompoundWidget` |
 **Reflection** | Plain C++ Slate widget |

## Purpose & Role

`SLimenGridCell` renders one grid position and forwards preview states to an optional `ULimenGridCellWidget`. The parent grid view creates a Slate cell for each coordinate and calls the highlight helpers during drag-over/drop feedback. It does not determine whether a placement is valid itself.

## Properties

The public Slate builder arguments configure the displayed cell:

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Coordinates` | `FIntVector2` | Default value | `SLATE_ARGUMENT` | Grid coordinate rendered by this widget. |
 `GridCellSize` | `FVector2D` | Default value | `SLATE_ARGUMENT` | Pixel size used by the parent grid. |
 `CellWidget` | `TSubclassOf<ULimenGridCellWidget>` | Null | `SLATE_ARGUMENT` | Optional UMG widget class used to render/highlight the cell. |
 `WorldContext` | `TWeakObjectPtr<UWorld>` | Unset | `SLATE_ARGUMENT` | World used when creating the UMG child. |

## Functions

### `SLimenGridCell` / `Construct`
```cpp
SLimenGridCell() = default;
void Construct(const FArguments& InArgs);
```
* **Specifiers:** C++ constructor and Slate builder method
* **Parameters:** `InArgs` — Builder arguments listed above.
* **Returns:** A default Slate cell, then nothing from `Construct`.
* **Behavior:** Copies coordinates, dimensions, widget class and world context. If a widget class is configured, creates a strong-held `ULimenGridCellWidget`, checks that creation succeeded and places it in the compound widget; otherwise the cell has no UMG child.

### `RemoveHighlight` / `SetInvalidPlacementHighlight` / `SetValidPlacementHighlight`
```cpp
void RemoveHighlight();
void SetInvalidPlacementHighlight();
void SetValidPlacementHighlight();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** When the UMG child exists, forwards `None`, `InvalidPlacement` or `ValidPlacement` respectively to `SetPlacementHighlightCase`. If no child exists, each method does nothing.

## Lifecycle & Usage Notes

The grid panel owns the Slate cell widget and its UMG child is retained through a strong object pointer. Without a configured `CellWidget` class, placement can still proceed but there is no visible highlight.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [ULimenGridCellWidget](limen-interaction-api-ulimen-grid-cell-widget.md)
* [SLimenGridInventory](limen-interaction-api-slimen-grid-inventory.md)