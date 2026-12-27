# ULimenGridInventoryWidget

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Widgets/LimenGridInventoryWidget.h"` |
 **Inherits** | `UWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenGridInventoryWidget` is the UMG/editor wrapper for the Slate `SLimenGridInventory` view. It exposes the inventory component, cell/item widget classes, drag decorator, cell dimensions and rotation key as editable properties. It creates the Slate view during `RebuildWidget`, releases it with the Slate resources, and can rebind an already-created view to another inventory.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `CellWidget` | `TSubclassOf<ULimenGridCellWidget>` | Null | `UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")` | UMG widget class for grid cells and placement highlights. |
 `ItemDisplayWidget` | `TSubclassOf<ULimenGridItemWidget>` | Null | `UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")` | UMG widget class for occupied item entries. |
 `DragDropDecoratorWidget` | `TSubclassOf<ULimenDragDropDecoratorWidget>` | Null | `UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")` | Optional UMG widget class for the drag decorator. |
 `CellSize` | `FVector2D` | `(32,32)` | `UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")` | Pixel dimensions for each grid cell. |
 `RotateItemKey` | `FKey` | `EKeys::R` | `UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")` | Key forwarded to Slate to rotate an active dragged item. |
 `GridInventoryComponent` | `TWeakObjectPtr<ULimenGridInventoryComponent>` | Unset | Private C++ member | Inventory component bound to the Slate view. |

## Functions

### `ULimenGridInventoryWidget`
```cpp
ULimenGridInventoryWidget();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** A grid widget with 32-by-32 cells and `R` as its rotation key.
* **Behavior:** Initializes those two editable defaults; widget classes and inventory remain unset.

### `BindInventory`
```cpp
UFUNCTION(BlueprintCallable)
void BindInventory(ULimenGridInventoryComponent* InInventory);
```
* **Specifiers:** BlueprintCallable
* **Parameters:** `InInventory` — Component to display; may be null.
* **Returns:** Nothing.
* **Behavior:** Stores a weak reference and, if the Slate view already exists, calls `SetInventory` on it. If called before Slate construction, `RebuildWidget` uses the stored component.

### `RebuildWidget`
```cpp
virtual TSharedRef<SWidget> RebuildWidget() override;
```
* **Specifiers:** Protected override
* **Parameters:** None.
* **Returns:** Overlay containing a newly constructed `SLimenGridInventory`.
* **Behavior:** Passes the current inventory, cell size, widget classes, rotation key and decorator class to the Slate builder, then centers the view in an overlay.

### `ReleaseSlateResources`
```cpp
virtual void ReleaseSlateResources(bool bReleaseChildren) override;
```
* **Specifiers:** Public override
* **Parameters:** `bReleaseChildren` — Passed to the base UWidget implementation.
* **Returns:** Nothing.
* **Behavior:** Calls the base method and resets the stored Slate grid pointer.

## Lifecycle & Usage Notes

Set the inventory and visual classes in the widget defaults or call `BindInventory` at runtime. The wrapper's inventory reference is weak; the owning gameplay system must keep the component alive. Rebuilding Slate creates a new grid view and its own inventory-update subscription.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [Grid Inventory Quick Start](limen-interaction-quickstart-grid-inventory.md)
* [ULimenGridInventoryComponent](limen-interaction-api-ulimen-grid-inventory-component.md)
* [SLimenGridInventory](limen-interaction-api-slimen-grid-inventory.md)