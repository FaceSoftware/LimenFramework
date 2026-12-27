# ULimenGridInventoryComponent

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/LimenGridInventoryComponent.h"` |
 **Inherits** | `UActorComponent`, `ILimenInventory` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenGridInventoryComponent` implements `ILimenInventory` with a two-dimensional placement model. A data asset defines each item's footprint and stacking policy; a root cell owns the stack, while child cells point back to that root for items spanning multiple grid positions. It supports first-fit insertion, explicit-coordinate placement, rotation, stack movement and layout notifications.

The component replicates item actors with their root coordinates and rotation through a Fast Array. Client receive logic replays placements and removes moving entries before re-adding them so swaps can be reconciled. The layout-mutating public methods do not enforce authority themselves; in networked use, perform mutations on the authoritative owner so the replicated Fast Array remains the source of client state.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ItemDatabase` | `TObjectPtr<ULimenGridItemDatabase>` | Null | `UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inventory")` | Definition asset used to find an item's size, icon and stack rules. Placement fails when the asset or matching definition is missing. |
 `Size` | `FIntVector2` | Default-initialized; configure in component defaults | `UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inventory")` | Grid width and height in cells. `InitializeComponent` allocates `Size.X * Size.Y` cells. |
 `OnInventoryUpdated` | `FInventoryUpdate` | Empty multicast delegate | Public member | Broadcast after layout changes caused by adding, removing or moving items. |
 `OnInventoryRefreshed` | `FInventoryUpdate` | Empty multicast delegate | Public member | Exposed through the `ILimenInventory` contract; the grid implementation does not broadcast it in the current source. |
 `OnItemFailedToAdd` | `FInventoryItemUpdate` | Empty multicast delegate | Public member | Exposed through the `ILimenInventory` contract; failed grid placements return false but do not broadcast this delegate in the current source. |
 `OnItemAdded` | `FInventoryItemUpdate` | Empty multicast delegate | Public member | Broadcast when an item is added, including a stack insertion. |
 `OnItemRemoved` | `FInventoryItemUpdate` | Empty multicast delegate | Public member | Broadcast when an item is removed from the grid. |
 `OnItemUpdated` | `FInventoryItemUpdate` | Empty multicast delegate | Public member | Broadcast alongside item-added and item-removed notifications; moves broadcast inventory-updated only. |

## Functions

### `ULimenGridInventoryComponent`
```cpp
ULimenGridInventoryComponent();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** A replicated grid inventory component.
* **Behavior:** Enables component replication and initialization. Grid cells are allocated during `InitializeComponent`, not in the constructor.

### `InitializeComponent` / `UninitializeComponent`
```cpp
virtual void InitializeComponent() override;
virtual void UninitializeComponent() override;
```
* **Specifiers:** Overrides
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Initialization associates the replicated Fast Array with this inventory and allocates one empty cell per configured grid coordinate. Uninitialization calls the base implementation and empties cell storage.

### `GetLifetimeReplicatedProps`
```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** Override
* **Parameters:** `OutLifetimeProps` — Unreal replication-property output.
* **Returns:** Nothing.
* **Behavior:** Registers `ReplicatedItems` for push-model/rep-notify replication.

### Inventory delegate accessors
```cpp
FInventoryUpdate& GetOnInventoryUpdated() override;
FInventoryUpdate& GetOnInventoryRefreshed() override;
FInventoryItemUpdate& GetOnItemFailedToAdd() override;
FInventoryItemUpdate& GetOnItemAdded() override;
FInventoryItemUpdate& GetOnItemRemoved() override;
FInventoryItemUpdate& GetOnItemUpdated() override;
```
* **Specifiers:** `ILimenInventory` overrides; C++ only
* **Parameters:** None.
* **Returns:** Mutable references to this component's delegates.
* **Behavior:** Return their corresponding member delegate without wrapping or copying it. The refreshed and failed-to-add delegates are available but not broadcast by this implementation.

### `AddItem` / `AddItems`
```cpp
bool AddItem(const FItemScriptInterface& Item) override;
int32 AddItems(const TArray<FItemScriptInterface>& NewItems) override;
```
* **Specifiers:** `ILimenInventory` overrides; C++ only
* **Parameters:** `Item` / `NewItems` — Item interface(s) to place.
* **Returns:** Whether one item was added, or the number added from the list.
* **Behavior:** Single insertion searches for the first valid location and rotation, then places the item there. Batch insertion repeats that first-fit check for each item and counts successful placements; each placement updates the layout immediately.

### `GetItem`
```cpp
FItemScriptInterface GetItem(const TSubclassOf<ABaseItemClass>& Class) override;
bool GetItem(const FItemScriptInterface& Item) override;
FItemScriptInterface GetItem(const FIntVector2& Coordinates);
```
* **Specifiers:** The first two override `ILimenInventory`; the coordinate overload is C++ only.
* **Parameters:** `Class` — Actor class to retrieve; `Item` — Exact item interface to remove; `Coordinates` — Grid cell identifying the root or one of its footprint cells.
* **Returns:** Removed interface or success flag; coordinate overload returns the removed item or empty.
* **Behavior:** Class retrieval peeks for the first matching item, finds its root and removes it. Exact retrieval first checks membership, then removes the specified instance from its root stack. Coordinate retrieval removes one item from the cell's root stack, returning empty for an unoccupied cell. Removal broadcasts item/inventory notifications and replicates the change on authority.

### `GetItems`
```cpp
TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& Class) override;
TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& ItemsClass, int32 Count) override;
int32 GetItems(const TArray<FItemScriptInterface>& Items) override;
TArray<FItemScriptInterface> GetItems() override;
TArray<FItemScriptInterface> GetItemStack(const FIntVector2& Coordinates);
```
* **Specifiers:** First four override `ILimenInventory`; `GetItemStack` is C++ only.
* **Parameters:** `Class`/`ItemsClass` — Item class filter; `Count` — Maximum number to remove; `Items` — Requested exact instances; `Coordinates` — Stack root or footprint cell.
* **Returns:** Removed items or removal count.
* **Behavior:** Class-only and unfiltered retrieval repeatedly remove matching items until none remain. Count retrieval removes up to `Count` and returns empty for non-positive count. Array retrieval attempts each requested instance. `GetItemStack` drains the stack rooted at the given coordinate.

### `PeekItem` / `PeekItems`
```cpp
FItemScriptInterface PeekItem(const TSubclassOf<ABaseItemClass>& ItemClass) const override;
TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemClass) const override;
TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemClass, int32 Count) const override;
TArray<FItemScriptInterface> PeekItems() const override;
TArray<FItemScriptInterface> PeekItems(const FIntVector2& Coordinates) const;
```
* **Specifiers:** First four override `ILimenInventory`; coordinate overload is C++ only.
* **Parameters:** `ItemClass` — Actor class filter; `Count` — Maximum number to return; `Coordinates` — Cell to inspect.
* **Returns:** Matching item interface(s) without removing them.
* **Behavior:** Class searches walk the grid and deduplicate footprint-spanning items with a set. The count variant returns as soon as the requested number has been accumulated (and returns empty for non-positive count). Parameterless peek returns all items. Coordinate peek resolves a child to its parent and returns a copy of that root's stack; the coordinate must be within the configured grid.

### Inventory queries
```cpp
bool ContainsItem(const FItemScriptInterface& Item) const override;
bool CanAddItem(const FItemScriptInterface& Item) const override;
int32 CanAddItems(const TArray<FItemScriptInterface>& Items) const override;
bool IsEmpty() const override;
bool IsFull() const override;
```
* **Specifiers:** `ILimenInventory` overrides; C++ only
* **Parameters:** `Item` — Item to find/test; `Items` — Candidate items.
* **Returns:** Whether the item is present/eligible, eligible item count, or empty/full state.
* **Behavior:** `ContainsItem` searches cell stacks. `CanAddItem` tests whether any coordinate/orientation fits. `CanAddItems` independently tests each supplied item against the same current layout and sums the results. `IsEmpty` tests whether any cell is occupied; `IsFull` returns true only when every cell is occupied.

### Explicit placement and stack operations
```cpp
bool AddItem(const FItemScriptInterface& Item, const FIntVector2& Coordinates, const bool bRotate);
void AddItemChecked(const FItemScriptInterface& Item);
void AddItems(TArray<FItemScriptInterface>& Items, const FIntVector2& Coordinates, const bool bRotate);
```
* **Specifiers:** C++ only
* **Parameters:** `Item` or mutable `Items` — Item(s) to place; `Coordinates` — Requested root; `bRotate` — Whether to swap the item's configured dimensions.
* **Returns:** Explicit single add returns success; checked/batch variants return nothing.
* **Behavior:** Explicit add checks the definition and footprint/stack constraints, then updates the root/child layout and emits notifications. `AddItemChecked` searches for a valid first-fit location and uses `verify` on both search and insertion. Coordinate `AddItems` pops items from the input array until it is empty or the next item cannot be added at that location; on the first failure it pushes that item back and stops.

### Placement and movement validation
```cpp
bool CanAddItem(const FItemScriptInterface& Item, FIntVector2& OutCoordinates, bool& bOutRotate) const;
bool CanAddItemAt(const FItemScriptInterface& Item, const FIntVector2& Coordinates, const bool bRotate) const;
int32 CanAddStackAt(const TArray<FItemScriptInterface>& Items, const FIntVector2& Coordinates, const bool bRotate) const;
bool CanMoveItemTo(const FItemScriptInterface& Item, const FIntVector2& Coordinates, const bool bRotate) const;
int32 CanMoveStackTo(const TArray<FItemScriptInterface>& Items, const FIntVector2& Coordinates, const bool bRotate) const;
```
* **Specifiers:** C++ only
* **Parameters:** Item(s), requested root coordinates and rotation; `OutCoordinates`/`bOutRotate` receive a first-fit choice.
* **Returns:** Fit/move eligibility or number of items that can fit/move.
* **Behavior:** First-fit add scans X then Y and tries unrotated before rotated. Explicit add requires a non-null item (checked with `check`), a database definition, rejects an item already present, and checks the full rotated footprint against grid bounds and current occupancy. Stacking is accepted only at the root cell for same-class stack-enabled items with matching rotation and remaining capacity. Move queries account for cells vacated by items in the moving set. `CanAddItems` and `CanAddStackAt` evaluate each candidate independently against the unchanged current layout; `CanMoveStackTo` evaluates the moving group together and accounts for cells vacated by its members.

### `MoveItem` / `MoveItemStack`
```cpp
bool MoveItem(const FItemScriptInterface& Item, const FIntVector2& NewCoordinates, const bool bRotate);
int32 MoveItemStack(const FIntVector2& From, const FIntVector2& To, const bool bRotate);
```
* **Specifiers:** C++ only
* **Parameters:** `Item` or `From` — Item/root to move; `NewCoordinates`/`To` — Destination root; `bRotate` — Destination orientation.
* **Returns:** Whether one item moved, or number of stack members moved.
* **Behavior:** `MoveItem` validates, removes the item, adds it at the destination and restores its previous position/orientation if insertion unexpectedly fails. `MoveItemStack` checks that some items can move, lifts the source stack before placing members, restores each item that cannot fit, and emits move notifications for successfully moved members. A stack already at the same coordinate/orientation reports its original count without changing layout.

### Grid queries
```cpp
FIntVector2 GetItemCoordinates(const FItemScriptInterface& Item) const;
FIntVector2 GetSize() const;
ULimenGridItemDatabase* GetItemDatabase() const;
const FInventoryCell* GetCell(const FIntVector2& Coordinates) const;
```
* **Specifiers:** C++ only
* **Parameters:** `Item` — Stored instance; `Coordinates` — Cell coordinate.
* **Returns:** Item root coordinate, grid dimensions, configured data asset, or a cell pointer.
* **Behavior:** Missing items return `FIntVector2(INDEX_NONE)`. `GetCell` converts the coordinate to the row-major cell index; callers must supply in-bounds coordinates. The public alias `FInventoryCell` names `FGridInventoryCell`.

### `ReplicateAddItem` / `ReplicateRemoveItem` / `ReplicateMoveItem`
```cpp
void ReplicateAddItem(const FItemScriptInterface& Item, const FIntVector2& Coordinates, bool bRotated);
void ReplicateRemoveItem(const FItemScriptInterface& Item, const FIntVector2& Coordinates);
void ReplicateMoveItem(const FItemScriptInterface& Item, const FIntVector2& NewCoordinates, bool bRotated);
```
* **Specifiers:** Protected C++ only
* **Parameters:** Item interface and placement coordinate/rotation; `NewCoordinates` identifies the move destination.
* **Returns:** Nothing.
* **Behavior:** Require a non-null item and authoritative owner (`check`). Add appends a Fast Array entry; remove finds the entry by actor pointer, removes it and marks the array dirty; move updates the existing entry's coordinate/rotation and marks it dirty.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnInventoryUpdated` | `FInventoryUpdate(TScriptInterface<ILimenInventory> Inventory)` | After item add, removal or move; movement emits this without item-added/removed events. |
 `OnInventoryRefreshed` | `FInventoryUpdate(TScriptInterface<ILimenInventory> Inventory)` | Not broadcast by this implementation. |
 `OnItemFailedToAdd` | `FInventoryItemUpdate(TScriptInterface<ILimenInventoryItem> Item)` | Not broadcast by this implementation. |
 `OnItemAdded` | `FInventoryItemUpdate(TScriptInterface<ILimenInventoryItem> Item)` | After successful item placement or stack addition. |
 `OnItemRemoved` | `FInventoryItemUpdate(TScriptInterface<ILimenInventoryItem> Item)` | After successful item removal. |
 `OnItemUpdated` | `FInventoryItemUpdate(TScriptInterface<ILimenInventoryItem> Item)` | Alongside added/removed notifications; not emitted for moves. |

## Lifecycle & Usage Notes

Set a positive grid size and a matching item database before initialization. All coordinates are row-major (`Y * Size.X + X`), and lower-level coordinate APIs assert on invalid coordinates rather than returning a safe empty result. Multi-cell children point into the component's cell array, so do not retain cell pointers across layout changes or uninitialization. Mutating operations have no authority gate, but replication helpers assert authority; use server-side mutations for networked inventories.

<!-- BUG: IsFull only checks for unoccupied cells, so a fully occupied grid can report full even when a root stack has capacity for another item. -->
<!-- BUG: CanAddItems and CanAddStackAt test each candidate against the unchanged current layout, so they can overcount a batch that competes for the same free cells or stack capacity. -->
<!-- BUG: GetCell indexes directly through CoordinateToIndex; invalid coordinates are asserted/indexed rather than returning null as its header comment promises. -->

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [Grid Inventory Quick Start](limen-interaction-quickstart-grid-inventory.md)
* [ILimenInventory](limen-interaction-api-ilimen-inventory.md)
* [FGridInventoryCell](limen-interaction-api-fgrid-inventory-cell.md)
* [FGridItemDefinition](limen-interaction-api-fgrid-item-definition.md)
* [ULimenGridItemDatabase](limen-interaction-api-ulimen-grid-item-database.md)
* [FLimenReplicatedGridInventoryArray](limen-interaction-api-flimen-replicated-grid-inventory-array.md)