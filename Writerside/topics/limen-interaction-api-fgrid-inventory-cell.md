# FGridInventoryCell

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/LimenGridInventoryComponent.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FGridInventoryCell` is the in-memory cell representation used by `ULimenGridInventoryComponent`. A root (parent) cell owns the item stack and grid definition; child cells in a multi-cell footprint point back to that root. Empty cells also have no parent, so `IsParent()` alone does not mean a cell contains an item.

## Properties

The cell's storage fields (`ParentCell`, `ChildCells`, `Items`, `GridItemDefinition`, `bItemRotated`) are private implementation state. Read and mutate them through the public functions below; a cell must remain owned by the grid array while child pointers refer to it.

## Functions

### Factories and constructor
```cpp
static FGridInventoryCell MakeParent();
static FGridInventoryCell MakeParent(const FGridItemDefinition& Definition, const TScriptInterface<ILimenInventoryItem>& InItem, bool bItemRotated);
static FGridInventoryCell MakeParent(const FGridItemDefinition& Definition, const TArray<TScriptInterface<ILimenInventoryItem>>& InItems, bool bItemRotated);
static FGridInventoryCell MakeChild(FGridInventoryCell* Parent);
FGridInventoryCell();
```
* **Specifiers:** C++ only
* **Parameters:** `Definition` — Item footprint/stack definition; `InItem`/`InItems` — Item(s) at the root; `bItemRotated` — Footprint rotation; `Parent` — Required root cell.
* **Returns:** Empty or populated root cells, a child referencing the supplied root, or a default empty root.
* **Behavior:** The default root has no parent and is unrotated. Populated root factories copy the definition, item(s) and rotation; the stack factory checks that all item actors use the same class in checked builds. `MakeChild` checks that the pointer is non-null and already a root.

### `IsParent` / `IsOccupied` / `GetParent` / `GetChildren`
```cpp
bool IsParent() const;
bool IsOccupied() const;
FGridInventoryCell* GetParent() const;
const TArray<FGridInventoryCell*>& GetChildren() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Whether this cell has no parent; whether its root has items; its parent pointer (null for a root); or the root's child-cell list.
* **Behavior:** Child occupancy and child-list lookup delegate to the root. The root's `GetChildren()` excludes the root itself.

### `GetItem` / `GetItems`
```cpp
TScriptInterface<ILimenInventoryItem> GetItem();
bool GetItem(const TScriptInterface<ILimenInventoryItem>& Instance);
TArray<TScriptInterface<ILimenInventoryItem>> GetItems();
```
* **Specifiers:** C++ only
* **Parameters:** `Instance` — Specific stack member to remove; passing an empty interface takes one item through the no-argument path.
* **Returns:** The popped interface, removal success, or all removed interfaces.
* **Behavior:** Child calls delegate to the root. The no-argument overload pops the last stack member and assumes the stack is non-empty. The interface overload removes one exact instance and checks that at most one match was removed; if `Instance` is null it instead pops any item and returns whether that result was non-null. The array overload moves out the entire root stack.

### `PeekItems`
```cpp
const TArray<TScriptInterface<ILimenInventoryItem>>& PeekItems() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Const reference to the root stack.
* **Behavior:** A child returns its root's item array; no copy or mutation occurs.

### `GetItemClass` / `GetDefinition`
```cpp
TSubclassOf<AActor> GetItemClass() const;
const FGridItemDefinition* GetDefinition() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The root definition's item class or a pointer to its definition.
* **Behavior:** Child calls resolve through the parent. `GetDefinition()` returns the address of the stored definition even for an empty root; it is not nullable for a valid cell object.

### `AddChild` / `AddItem`
```cpp
void AddChild(FGridInventoryCell* Child);
void AddItem(const TScriptInterface<ILimenInventoryItem>& Item);
```
* **Specifiers:** C++ only
* **Parameters:** `Child` — Cell to attach to the root; `Item` — Non-empty item whose actor class matches the root definition.
* **Returns:** Nothing.
* **Behavior:** `AddChild` delegates from a child to the root and appends the pointer. `AddItem` likewise delegates to the root, checks that the interface exists and its actor class equals the definition class, then appends to the stack.

### `GetItemSize` / `IsItemRotated`
```cpp
FIntVector2 GetItemSize() const;
bool IsItemRotated() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The definition size in grid cells, swapped when rotated; or the root rotation state.
* **Behavior:** Child cells resolve size and rotation from their parent.

## Lifecycle & Usage Notes

Child cells store raw pointers into the owning grid component's cell array. The grid component reconstructs/clears cells as layouts change; do not retain a cell pointer beyond the owning inventory's current layout. Calling `GetItem()` on an empty root will invoke `TArray::Pop` and is not guarded here.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [Grid Inventory Quick Start](limen-interaction-quickstart-grid-inventory.md)
* [ULimenGridInventoryComponent](limen-interaction-api-ulimen-grid-inventory-component.md)
* [FGridItemDefinition](limen-interaction-api-fgrid-item-definition.md)