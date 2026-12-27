# FGridEntryDragDropOperation

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Widgets/LimenGridInventoryEntryWidget.h"` |
 **Inherits** | `FDragDropOperation` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FGridEntryDragDropOperation` carries a dragged grid stack's source coordinate, source cell, rotation, cell pixel size and owning inventory through Slate drag-and-drop. It provides the cursor decorator and the values used by `SLimenGridInventory` to validate and perform a move. It is not a UObject or reflected operation.

## Properties

The operation's stored state is private: cursor position, origin coordinate, cell dimensions, rotation flag, a strong decorator widget pointer, a raw source-cell pointer and a weak source-inventory pointer. Access it through the public functions below; the source cell remains owned by the grid inventory.

## Functions

### `FGridEntryDragDropOperation`
```cpp
explicit FGridEntryDragDropOperation(const FIntVector2& Coordinates,
                                    const FVector2D& GridCellSize,
                                    const FGridInventoryCell* InGridInventoryCell,
                                    ULimenGridInventoryComponent* BoundInventoryComponent,
                                    bool bRotate,
                                    ULimenDragDropDecoratorWidget* DecoratorWidget);
```
* **Specifiers:** C++ constructor
* **Parameters:** `Coordinates` — Original item root; `GridCellSize` — Cell pixel dimensions; `InGridInventoryCell` — Source cell; `BoundInventoryComponent` — Source inventory; `bRotate` — Initial item orientation; `DecoratorWidget` — Optional strong-held UMG decorator.
* **Returns:** A drag operation with no new drag window.
* **Behavior:** Copies source placement values, stores the cell pointer and weak inventory reference, sets `bCreateNewWindow` false and retains the decorator if non-null.

### `OnDragged`
```cpp
virtual void OnDragged(const FDragDropEvent& DragDropEvent) override;
```
* **Specifiers:** Override
* **Parameters:** `DragDropEvent` — Slate drag event.
* **Returns:** Nothing.
* **Behavior:** Calls the base operation and updates the saved cursor position from the event's screen-space position.

### `GetDefaultDecorator`
```cpp
virtual TSharedPtr<SWidget> GetDefaultDecorator() const override;
```
* **Specifiers:** Override
* **Parameters:** None.
* **Returns:** A Slate box containing the custom decorator widget when valid, otherwise an image using the item's definition brush.
* **Behavior:** Computes the box size from cell pixel size times item footprint, swaps dimensions when rotated and sets render opacity to `0.5`. It dereferences the stored grid cell/definition; construct the operation with a valid source cell and item definition.

### `GetDecoratorPosition`
```cpp
virtual FVector2D GetDecoratorPosition() const override;
```
* **Specifiers:** Override
* **Parameters:** None.
* **Returns:** Screen position for the decorator's top-left corner.
* **Behavior:** Centers the rotated/non-rotated footprint around the saved cursor position.

### Item and source accessors
```cpp
const FSlateBrush& GetItemBrush() const;
FIntVector2 GetCoordinates() const;
FIntVector2 GetItemGridSize() const;
const TArray<TScriptInterface<ILimenInventoryItem>>& GetBoundItems() const;
ULimenGridInventoryComponent* GetBoundInventoryComponent() const;
bool ShouldRotateItem() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Definition brush, source coordinate, rotated footprint size, source stack by const reference, source component or current rotation flag.
* **Behavior:** The item/brush accessors read through the stored cell pointer. The inventory accessor resolves the weak pointer and may return null if the source component expired.

### `RotateItem`
```cpp
void RotateItem();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Toggles the operation's rotation flag; grid placement preview and drop logic read the new value.

## Lifecycle & Usage Notes

The operation holds `GridCell` as a raw pointer into the source component's cell array, so destroying or reinitializing that inventory during a drag invalidates the pointer. The decorator is strongly held for the operation lifetime, while the inventory reference is weak. The rotate key is handled by the enclosing grid Slate widget.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [Grid Inventory Quick Start](limen-interaction-quickstart-grid-inventory.md)
* [SLimenGridInventory](limen-interaction-api-slimen-grid-inventory.md)
* [SLimenGridItem](limen-interaction-api-slimen-grid-item.md)