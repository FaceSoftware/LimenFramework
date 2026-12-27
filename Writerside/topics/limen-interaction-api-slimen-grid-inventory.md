# SLimenGridInventory

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Widgets/LimenGridInventoryWidget.h"` |
 **Inherits** | `SCompoundWidget` |
 **Reflection** | Plain C++ Slate widget |

## Purpose & Role

`SLimenGridInventory` renders a `ULimenGridInventoryComponent` as overlaid cell and item Slate grids. It subscribes to inventory updates, rebuilds its view when they occur, highlights valid/invalid placement during drag-over, and routes drops to either a move within one inventory or a transfer between inventories. It also handles the configured key for rotating an active drag operation.

## Properties

The Slate builder arguments configure the public view:

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Inventory` | `ULimenGridInventoryComponent*` | Null | `SLATE_ARGUMENT` | Grid inventory rendered and targeted by this view. |
 `CellSize` | `FVector2D` | Default value | `SLATE_ARGUMENT` | Pixel width/height of each cell. |
 `CellWidget` | `TSubclassOf<ULimenGridCellWidget>` | Null | `SLATE_ARGUMENT` | Optional UMG cell/highlight widget class. |
 `ItemDisplayWidget` | `TSubclassOf<ULimenGridItemWidget>` | Null | `SLATE_ARGUMENT` | Optional UMG item-entry display class. |
 `RotateItemKey` | `FKey` | Default value | `SLATE_ARGUMENT` | Input key that toggles the active drag's rotation. |
 `DragDropDecoratorWidget` | `TSubclassOf<ULimenDragDropDecoratorWidget>` | Null | `SLATE_ARGUMENT` | Optional custom drag decorator class. |

## Functions

### `SLimenGridInventory` / `Construct`
```cpp
SLimenGridInventory();
void Construct(const FArguments& InArgs);
```
* **Specifiers:** C++ constructor and Slate builder method
* **Parameters:** `InArgs` — Builder arguments listed above.
* **Returns:** An uninitialized Slate view, then nothing from `Construct`.
* **Behavior:** `Construct` binds the requested inventory, copies cell/widget/key/decorator arguments and creates the overlaid grid panels.

### `SetInventory`
```cpp
void SetInventory(ULimenGridInventoryComponent* InInventory);
```
* **Specifiers:** C++ only
* **Parameters:** `InInventory` — New grid component; null clears the binding.
* **Returns:** Nothing.
* **Behavior:** Removes the prior inventory delegate handle when its component is still valid, stores the new weak reference, records its dimensions and binds `InventoryUpdate` to `OnInventoryUpdated`. A null component resets size to zero. It rebuilds the Slate grid after changing the binding.

### `SupportsKeyboardFocus`
```cpp
virtual bool SupportsKeyboardFocus() const override;
```
* **Specifiers:** Override
* **Parameters:** None.
* **Returns:** Always `true`.
* **Behavior:** Enables the widget to receive keyboard input for drag rotation.

### `OnDragOver`
```cpp
virtual FReply OnDragOver(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
```
* **Specifiers:** Override
* **Parameters:** Slate geometry and drag event.
* **Returns:** Handled when a drag operation and footprint are available, even when the preview is marked invalid; otherwise unhandled.
* **Behavior:** Computes a clamped root coordinate and occupied footprint, clears prior highlights, then checks whether the dragged stack can move within this inventory or be added from another inventory. It highlights each footprint cell valid or invalid based on that check. The view relies on an active inventory binding and valid cell widgets.

### `OnDrop`
```cpp
virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
```
* **Specifiers:** Override
* **Parameters:** Slate geometry and drag event.
* **Returns:** Unhandled if no root coordinate/operation can be resolved; otherwise handled and ends the drag, even if no placement is accepted.
* **Behavior:** For the same source/destination inventory, validates and calls `MoveItemStack`. For a different source, validates some capacity, drains the source stack, adds as many as fit at the destination, returns leftovers to their original source coordinate/orientation, and if necessary tries first-fit source placement. It logs warnings/errors when items cannot be restored. Finally clears highlight and active-operation state.

### `OnDragLeave`
```cpp
virtual void OnDragLeave(const FDragDropEvent& DragDropEvent) override;
```
* **Specifiers:** Override
* **Parameters:** `DragDropEvent` — Leaving drag event.
* **Returns:** Nothing.
* **Behavior:** Calls the base Slate implementation, resets the active operation and clears all placement highlights.

### `OnKeyDown`
```cpp
virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
```
* **Specifiers:** Override
* **Parameters:** Slate geometry and key event.
* **Returns:** Parent reply when already handled; otherwise handled only when the key matches `RotateItemKey` and an operation is active.
* **Behavior:** Toggles the active operation's rotation. Placement preview reflects the new rotation on subsequent drag-over processing.

## Lifecycle & Usage Notes

`SetInventory` uses `AddSP` for its update subscription and removes the previous handle before rebinding. Every inventory update rebuilds cell/item panels. A cross-inventory drop first removes the full source stack only after the destination preflight reports at least one movable item; remaining items are returned to their original source layout where possible. Configure a nonzero cell size and valid widget classes/world context as needed.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [Grid Inventory Quick Start](limen-interaction-quickstart-grid-inventory.md)
* [ULimenGridInventoryWidget](limen-interaction-api-ulimen-grid-inventory-widget.md)
* [FGridEntryDragDropOperation](limen-interaction-api-fgrid-entry-drag-drop-operation.md)
* [SLimenGridItem](limen-interaction-api-slimen-grid-item.md)
* [SLimenGridCell](limen-interaction-api-slimen-grid-cell.md)