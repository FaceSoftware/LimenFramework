# SLimenGridItem

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Widgets/LimenGridInventoryEntryWidget.h"` |
 **Inherits** | `SCompoundWidget` |
 **Reflection** | Plain C++ Slate widget |

## Purpose & Role

`SLimenGridItem` is the Slate entry placed over an occupied root cell in the grid view. It can host a configured `ULimenGridItemWidget`, supplying that widget with a snapshot of the stack and layout, and it starts `FGridEntryDragDropOperation` for a valid item cell. It is a view/interaction adapter; the owning grid component performs inventory mutations after the drop.

## Properties

The Slate builder arguments configure the public view inputs:

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `BoundInventoryComponent` | `ULimenGridInventoryComponent*` | Null | `SLATE_ARGUMENT` | Inventory that owns the represented cell. |
 `GridCell` | `const FGridInventoryCell*` | Null | `SLATE_ARGUMENT` | Cell/root stack to display and drag. |
 `Coordinates` | `FIntVector2` | Default value | `SLATE_ARGUMENT` | Root coordinate in the inventory. |
 `GridCellSize` | `FVector2D` | Default value | `SLATE_ARGUMENT` | Pixel size of one grid cell. |
 `CellWidget` | `TSubclassOf<ULimenGridItemWidget>` | Null | `SLATE_ARGUMENT` | UMG item display widget class. |
 `DragDropDecoratorWidget` | `TSubclassOf<ULimenDragDropDecoratorWidget>` | Null | `SLATE_ARGUMENT` | Optional UMG decorator class for drag visuals. |
 `WorldContext` | `TWeakObjectPtr<UWorld>` | Unset | `SLATE_ARGUMENT` | World used when creating UMG widgets. |

## Functions

### `SLimenGridItem` / `Construct`
```cpp
SLimenGridItem();
void Construct(const FArguments& InArgs);
```
* **Specifiers:** C++ constructor and Slate builder method
* **Parameters:** `InArgs` — Builder arguments listed above.
* **Returns:** A default Slate item widget, then nothing from `Construct`.
* **Behavior:** The constructor initializes `GridCell` to null. `Construct` copies the arguments into widget state and invokes its internal display-widget creation. If no item widget class is supplied, the Slate compound widget remains without that child.

### `OnMouseButtonDown`
```cpp
virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
```
* **Specifiers:** Override
* **Parameters:** Slate geometry and pointer event.
* **Returns:** Handled with left-button drag detection for the left mouse button; otherwise unhandled.
* **Behavior:** Requests a drag gesture using this widget as the drag detector. It does not begin the drag until Slate calls `OnDragDetected`.

### `OnDragDetected`
```cpp
virtual FReply OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
```
* **Specifiers:** Override
* **Parameters:** Slate geometry and drag-detected pointer event.
* **Returns:** Unhandled unless a cell exists, contains items and has a valid item definition/class; otherwise handled with a new grid drag operation.
* **Behavior:** Optionally creates the configured decorator using `WorldContext`, fills it with `FDragDropOperationData`, then creates an operation from the root coordinate, cell dimensions, source cell, inventory and current orientation. The custom decorator is optional; the operation supplies an image fallback.

## Lifecycle & Usage Notes

`Construct` creates a strong-held item widget when its class is set and checks that widget creation succeeds. The data passed to it uses a copied item-interface array and the current orientation. Dragging requires a valid cell definition because the operation reads its icon and footprint.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [Grid Inventory Quick Start](limen-interaction-quickstart-grid-inventory.md)
* [ULimenGridItemWidget](limen-interaction-api-ulimen-grid-item-widget.md)
* [FGridEntryDragDropOperation](limen-interaction-api-fgrid-entry-drag-drop-operation.md)