# Grid Inventory

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Entry Point** | `ULimenGridInventoryComponent` (data) and `ULimenGridInventoryWidget` (UI) |
 **Dependencies** | Public: `Core`, `LimenCore`, `LimenSaveSystem`, `GameplayTags`. Private: `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `UMG`, `InputCore`, `NetCore`, `LimenWidgets`, `LimenSaveSystem` |

## Overview & Problem Solved

The grid inventory stores item actors as rectangles in a two-dimensional grid, with rotation and per-class stacking, replicates the layout from the server to clients, and ships a drag-and-drop widget. Use it when item size and position matter. Otherwise use the simpler [Inventory](limen-interaction-system-inventory.md).

Like the other inventories, it only tracks references. Adding an item does not pick up, hide or attach the actor; see [Items and Item Actions](limen-interaction-system-items.md).

<warning>
<p>Replication is one-way. The component has no RPCs and the widget calls it directly, so a drag-and-drop on a client changes only that client's copy. Also remove an item from the grid before destroying its actor, because the grid's references are not visible to the garbage collector.</p>
</warning>

## Architecture & Key Components

The component owns a flat array of `Size.X * Size.Y` cells. A **root cell** (the top-left cell of a footprint) holds the item stack, a copy of the item definition and the rotation flag. Every other covered cell is a **child** that points to its root. Coordinates start at `(0, 0)` in the top-left, with `X` as the column and `Y` as the row.

The UI depends on the component, not the other way round: the widget reads the component and subscribes to `OnInventoryUpdated`.

 Type | Role |
 :--- | :--- |
 [`ULimenGridInventoryComponent`](limen-interaction-api-ulimen-grid-inventory-component.md) | Implements [`ILimenInventory`](limen-interaction-api-ilimen-inventory.md) over the cell array and owns replication. |
 [`ULimenGridItemDatabase`](limen-interaction-api-ulimen-grid-item-database.md) | Data asset that maps item classes to definitions. |
 [`FGridItemDefinition`](limen-interaction-api-fgrid-item-definition.md) | One database row: `Class`, `Size` (default 1x1), `Icon` (default tint transparent), `bCanStack` (default `false`), `StackLimit` (default 2). |
 [`FGridInventoryCell`](limen-interaction-api-fgrid-inventory-cell.md) | Root or child cell. |
 [`FInventoryCellUpdate`](limen-interaction-api-finventory-cell-update.md) | Root coordinate, cell and rotation passed to the internal notification helpers. |
 [`FLimenReplicatedGridInventoryArray`](limen-interaction-api-flimen-replicated-grid-inventory-array.md) | Fast array that mirrors the layout to clients and reconciles after each receive. |
 [`FLimenReplicatedGridInventoryItem`](limen-interaction-api-flimen-replicated-grid-inventory-item.md) | One entry per stored actor: instance, root coordinate and rotation. |
 [`ULimenGridInventoryWidget`](limen-interaction-api-ulimen-grid-inventory-widget.md) | UMG wrapper around the Slate view. |
 [`SLimenGridInventory`](limen-interaction-api-slimen-grid-inventory.md) | Slate view: layout, highlighting, drop handling and the rotate key. |
 [`SLimenGridItem`](limen-interaction-api-slimen-grid-item.md) | Slate entry for one root cell; starts drags. |
 [`SLimenGridCell`](limen-interaction-api-slimen-grid-cell.md) | Slate wrapper for one background cell. |
 [`ULimenGridCellWidget`](limen-interaction-api-ulimen-grid-cell-widget.md) | Background cell visual with placement highlighting. |
 [`ULimenGridItemWidget`](limen-interaction-api-ulimen-grid-item-widget.md) | Visual for one stack, fed by [`FItemGridCellWidgetData`](limen-interaction-api-fitem-grid-cell-widget-data.md). |
 [`ULimenDragDropDecoratorWidget`](limen-interaction-api-ulimen-drag-drop-decorator-widget.md) | Optional custom drag visual, fed by [`FDragDropOperationData`](limen-interaction-api-fdrag-drop-operation-data.md). |
 [`FGridEntryDragDropOperation`](limen-interaction-api-fgrid-entry-drag-drop-operation.md) | State of an active drag. |
 [`EGridCellHighlightCase`](limen-interaction-api-egrid-cell-highlight-case.md) | `None`, `InvalidPlacement`, `ValidPlacement`. |

### Settings

Property | Owner | Meaning |
:--- | :--- | :--- |
`Size` | Component | Columns and rows. No initial value is set in the constructor. Must be configured before initialization. |
`ItemDatabase` | Component | Required for any placement. |
`CellWidget`, `ItemDisplayWidget`, `DragDropDecoratorWidget` | Widget | Widget classes; all default to none. |
`CellSize` | Widget | Default 32 x 32. |
`RotateItemKey` | Widget | Default `R`. |

The component's operations are C++ only. `ItemDatabase` and `Size` are Blueprint-readable, and `ULimenGridInventoryWidget::BindInventory` is the only Blueprint-callable function in this system.

## Lifecycle & Data Flow

### Initialization

1. The constructor enables component replication and sets `bWantsInitializeComponent`.
2. `InitializeComponent` assigns `ReplicatedItems.OwnerInventory` to the component, on server and clients alike, then allocates `Size.X * Size.Y` empty cells.
3. `GetLifetimeReplicatedProps` registers `ReplicatedItems` as a push-based property with `COND_None`.

Before initialization there are no cells. Placement queries return `false` and `IsEmpty` and `IsFull` both return `true`. With a non-zero `Size`, coordinate accessors assert, and so do the class-based and "all items" queries and removals, because they visit each coordinate.

### Runtime Execution

#### Placement rules

`CanAddItemAt(Item, Coordinates, bRotate)` returns `false` if there is no database, the item is already stored, the database has no definition for the item's class, or the footprint (dimensions swapped when `bRotate` is set) leaves the grid. It asserts on a null item.

It accepts the placement when every covered cell is free. Otherwise it accepts only a **stack**, which requires all of the following:

* The requested coordinate is the existing stack's root cell.
* The stack has the same definition class and the database definition has `bCanStack` set.
* `bRotate` matches the stack's rotation.
* The stack holds fewer items than its `StackLimit`.

Definitions match the **exact** actor class; subclasses need their own rows. The grid ignores `ItemQuantity`: each actor counts as one. It does not check whether the actor is also stored in another inventory.

#### Adding

Method | Behaviour |
:--- | :--- |
`AddItem(Item)` | Searches with `CanAddItem` and places at the first hit. Returns `false` for a null, already stored, unregistered or non-fitting item. |
`AddItems(NewItems)` | Calls the same search for each item; returns how many were added. |
`AddItem(Item, Coordinates, bRotate)` | Places at the given root. A new footprint marks the root and its child cells; a stack only appends to the root. |
`AddItems(Items, Coordinates, bRotate)` | Pops from the end of the array into one location until a placement fails. Leftovers stay in the array. Asserts if an item is already stored. |
`AddItemChecked(Item)` | Same as `AddItem`, with `verify` on the result. |
`CanAddItem(Item, OutCoordinates, bOutRotate)` | Finds a placement without changing anything. The outputs are meaningful only when it returns `true`. |

The automatic search walks down each column and then moves to the next, trying unrotated before rotated at each cell. It takes the first valid cell, so it does not prefer an existing stack over an earlier free cell.

#### Removing and querying

Method | Behaviour |
:--- | :--- |
`GetItem(Coordinates)` | Removes the top item of the stack covering the cell; returns null for an empty cell. Root or child coordinates both work. |
`GetItemStack(Coordinates)` | Removes the whole stack, top item first. |
`GetItem(Item)` | Removes that exact instance; returns `false` if it is not stored. |
`GetItem(Class)` | Removes the top item of the first matching stack. |
`GetItems(Class)`, `GetItems(Class, Count)`, `GetItems()` | Remove all matches, up to `Count` matches, or everything. |
`GetItems(Items)` | Removes the listed instances; returns how many were removed. |
`PeekItems(Coordinates)` | Copy of the stack covering the cell. |
`PeekItem(Class)` | Bottom item of the first matching stack, which can differ from the instance `GetItem(Class)` removes. |
`PeekItems(Class)`, `PeekItems()` | All matching items. The order is not part of the contract. |
`PeekItems(Class, Count)` | At most `Count` matching items; empty when `Count <= 0`. |
`ContainsItem`, `GetItemCoordinates` | Instance lookup. The coordinate is the root, or `(-1, -1)`. |
`GetCell`, `GetSize`, `GetItemDatabase` | Accessors. |
`IsEmpty()`, `IsFull()` | Whether no cell, or every cell, is occupied. A grid with free cells that fit nothing is not "full", and a full grid may still have stack room. |

Class queries include subclasses. An emptied footprint is reset to free cells.

#### Moving

`CanMoveItemTo` and `CanMoveStackTo` treat cells that hold only moving items as free, so a move can overlap the item's own footprint.

* If every item is already at the target with the target rotation, the result is the number of items.
* Over free or vacated cells, the result is the number of items.
* Onto a matching stack (same root, class and rotation), the result is the remaining stack room, capped at the number of items.
* Otherwise the result is 0.

`CanMoveStackTo` takes its footprint from the first item's definition, so pass items from a single stack.

`MoveItem(Item, Coordinates, bRotate)` removes the instance and adds it at the target. If the add fails, it is restored at its original coordinate **and rotation**. It asserts on a null item and returns `false` for an item that is not stored. Calling it with the current position moves the item to the top of its stack.

`MoveItemStack(From, To, bRotate)` lifts the whole stack first, then places the items at the target in their original order. Items that don't fit a partially full target stack return to the source. It returns the number moved. A call that changes neither position nor rotation returns the stack size without events.

#### Notifications

Event | Delegates, in order |
:--- | :--- |
Add | `OnItemAdded`, `OnItemUpdated`, `OnInventoryUpdated`. |
Remove | `OnItemRemoved`, `OnItemUpdated`, `OnInventoryUpdated`. |
Move | `OnInventoryUpdated` only, once per moved item. |
Never broadcast | `OnInventoryRefreshed`, `OnItemFailedToAdd`. |

All delegates are native C++ delegates. Stack and bulk operations broadcast once per item. On the authority, the fast array is updated before the delegates fire.

#### Replication: server side

Only an authoritative owner writes to the fast array:

* **Add:** appends an entry and marks the item dirty.
* **Remove:** removes the entry for that actor and marks the array dirty.
* **Move:** updates the entry's `Coordinates` and `bRotated` and marks the item dirty.

The entry also declares `ItemClass` and `InventoryCellData`. The client code reads neither; `FGridInventoryCell` has no `UPROPERTY` members.

#### Replication: client side

1. **Removed entries:** `PreReplicatedRemove` removes the actor this entry had applied (`AppliedItem`, a local, non-replicated reference).
2. **Added or changed entries:** `PostReplicatedAdd` / `PostReplicatedChange` add the actor at the replicated coordinate and rotation if the entry has not applied it yet. A failed add leaves `AppliedItem` empty so it can be retried. Moves of applied entries are handled in the next step.
3. **After the receive:** `PostReplicatedReceive` first lifts every stored item whose position or rotation differs from its entry, then re-adds them all, so swaps don't collide. Moved items raise `OnInventoryUpdated`; items that can't be re-added raise the removal delegates. Finally, it retries every unapplied entry, such as an add that was blocked until another item moved away.

Entries whose `ItemInstance` doesn't resolve yet are skipped. <!-- TODO: verify that a late-resolving ItemInstance triggers another fast array callback so the entry gets applied. -->

Client stack membership follows the server, but the order within a stack may differ, so coordinate-based pops can return a different instance. Client and server should use the same `Size` and database; neither is replicated by this component.

#### Widget flow

1. `BindInventory` stores the component weakly. `RebuildWidget` creates `SLimenGridInventory`, centred in an overlay.
2. `SetInventory` unsubscribes from the previous component, caches the grid size, subscribes to `OnInventoryUpdated` and builds a cell layer and an item layer with aspect ratio `Size.X / Size.Y`.
3. The item layer creates one `SLimenGridItem` per root cell, spanning the footprint. Empty cells get hidden entries. Each entry's item widget receives `FItemGridCellWidgetData`.
4. Every `OnInventoryUpdated` rebuilds both layers, including all child UMG widgets.
5. Left-dragging an item starts an operation holding the root coordinate, rotation and cell. The drag does not start for an empty cell. The visual is the decorator widget if a class is assigned, otherwise the definition's `Icon`, at half opacity.
6. While dragging, the rotate key toggles rotation. Each drag-over computes a target root from the cursor and `CellSize`, then highlights the footprint as valid if `CanMoveStackTo` (same inventory) or `CanAddStackAt` (other inventory) is above 0.
7. A drop on the same inventory calls `MoveItemStack` and logs a warning if an approved move moves nothing.
8. A drop from another inventory reads the source rotation, takes the source stack and adds it to the target. Leftovers return to their source coordinate with their source rotation. If that fails, they are auto-placed in the source; if the source has no space, an error is logged and the item is left in neither inventory.

The drag ends after any drop, including an invalid one.

### Teardown

`UninitializeComponent` empties the cell array. It raises no removal events, does not drop or destroy the actors and does not notify bound widgets. Call `BindInventory(nullptr)` before destroying a component that a visible widget displays. `ReleaseSlateResources` releases the Slate view; its delegate binding is a weak `AddSP` binding.

The component provides no save or load support.

## Decoupling & Extension Points

* Subclass the cell, item and decorator widgets and implement the `PlacementHighlightCaseChanged`, `CellDataSet` and `OperationDataSet` events. `GetCellData()` and `GetOperationData()` return the last data.
* Create separate `ULimenGridItemDatabase` assets per inventory type. In cross-inventory drags, the **target** database must define the item.
* Embed `SLimenGridInventory` directly in Slate code. Always pass `.Inventory`, `.CellSize` and `.RotateItemKey`, because the Slate arguments declare no defaults.
* The protected `ReplicateAddItem`, `ReplicateRemoveItem` and `ReplicateMoveItem` are available to subclasses; they are not virtual and they assert on authority.
* The `ILimenInventory` overrides are virtual. The coordinate-based add, remove and move functions are not.

## Limitations & Edge Cases

### Networking

* **No authority checks on mutations, and no RPCs.** Route client requests through your own server RPC. `ULimenGridInventoryWidget` offers no hook for doing this on drop.
* **Client-side changes can persist.** A later receive restores a locally moved item, but not a locally removed one, and a locally added item with no server entry is never removed.
  <!-- BUG: client reconciliation does not restore a locally removed item (its entry's AppliedItem stays set) or remove a local-only item. -->
* The grid tests under `Limen.Interaction.GridInventory.*` are single-world and do not exercise replication, stack moves or the widgets.

### Component

* **Stored actors are not GC-tracked.** `Cells` and the stacks inside them are not `UPROPERTY` members. Destroying a stored actor leaves a dangling interface pointer. This also applies if a client destroys its copy of a stored actor.
  <!-- BUG: grid cell item references are not reflected, so destroyed item actors are neither kept alive nor cleared from the grid. -->
* **Cell methods are not exported.** `GetCell` is public, but `FGridInventoryCell` has no `LIMENINTERACTION_API`, so other modules cannot link its member functions in modular builds.
  <!-- BUG: FGridInventoryCell lacks LIMENINTERACTION_API although ULimenGridInventoryComponent::GetCell exposes it publicly. -->
* **Fit counts are optimistic.** `CanAddStackAt` and `CanAddItems` test each item independently without reserving space. They can exceed the stack limit or the free room. Trust the result of the add instead.
  <!-- BUG: CanAddStackAt and CanAddItems overestimate because each item is tested against the unchanged grid. -->
* **Coordinate accessors assert outside the grid.** This covers `GetItem`, `PeekItems`, `GetCell`, `GetItemStack` and the `From` argument of `MoveItemStack`.
  <!-- BUG: GetCell is documented to return null for invalid coordinates but asserts in CoordinateToIndex. -->
* **Definition sizes are not validated.** A zero or negative component in `Size` skips the bounds and overlap checks, which can lead to asserts or to stacking onto another class.
  <!-- BUG: FGridItemDefinition::Size is not clamped or validated before placement. -->
* **Some delegates don't match their declarations.** `OnItemUpdated` does not fire on moves, and `OnInventoryRefreshed` and `OnItemFailedToAdd` never fire.
  <!-- BUG: OnItemUpdated is documented for location changes but not broadcast on moves; OnInventoryRefreshed and OnItemFailedToAdd are never broadcast. -->
* Root cells keep a copy of the definition, so editing the database at runtime does not update stored footprints or stack limits.
* `Size` is read for allocation only at initialization. A subclass must not change it afterwards.

### Widgets

* **Drags track a cell, not an item.** The operation keeps a raw cell pointer and source coordinate. If the inventory changes mid-drag (gameplay or replication), the drop acts on whatever is at that cell.
  <!-- BUG: FGridEntryDragDropOperation holds a raw cell pointer and coordinate instead of item identity. -->
* **The preview can be wrong for oversized or mismatched footprints.** An item wider or taller than the target grid can highlight wrapped or wrong cells. Highlighting also uses the source database's size, while a target database may define a different one.
  <!-- BUG: SLimenGridInventory does not bounds-check placement cells per axis and previews the source footprint rather than the target definition. -->
* **Drag handlers assume a bound component.** `OnDragOver` and `OnDrop` do not null-check `InventoryComponent`. The stock wrapper gives an unbound view no content, but a custom layout may give it a hit area.
  <!-- BUG: SLimenGridInventory drag handlers dereference InventoryComponent without a null check. -->
* The cursor-to-cell mapping assumes cells are drawn at `CellSize`. A layout that stretches or shrinks the view offsets the target.
* A rotation change updates the highlight on the next drag-over. The icon is resized to the rotated box; custom item and decorator widgets must handle their own orientation.
* The rotate key is received only when the view or a descendant has keyboard focus.
  <!-- TODO: verify that focus reaches SLimenGridInventory during a drag. -->
* Blueprint decorators can read `Inventory` from `FDragDropOperationData`, but `GridCell` exposes no Blueprint properties.

## Related

* [Quick Start: Grid Inventory](limen-interaction-quickstart-grid-inventory.md)
* [Module Overview](limen-interaction-module-overview.md)
