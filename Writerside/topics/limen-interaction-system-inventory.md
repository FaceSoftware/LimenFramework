# Inventory

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Entry Point** | `ULimenInventoryComponent` |
 **Dependencies** | `Core`, `LimenCore`, `LimenSaveSystem`, `GameplayTags` (public); `CoreUObject`, `Engine`, `NetCore`, `UMG`, `LimenWidgets` (private) |

## Overview & Problem Solved

`ULimenInventoryComponent` is a replicated, list-style inventory of item **actors**, grouped by class and optionally limited by item count. Use it when position does not matter. For named equipment positions use [Slot Inventory](limen-interaction-system-slot-inventory.md), and for spatial layouts use [Grid Inventory](limen-interaction-system-grid-inventory.md).

The inventory is bookkeeping only. It does not call `PickUp` or `Drop`, and it does not hide or attach items that you add or remove. It spawns actors only for `StartingItems`, stack expansion and `LoadInventory`, and it destroys only actors it spawned during a failed stack expansion or a rejected load.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ILimenInventory`](limen-interaction-api-ilimen-inventory.md) | Common inventory contract: add, remove (`Get*`), query (`Peek*`), typed templates and six delegate accessors. Also implemented by the grid inventory. |
 [`ULimenInventoryComponent`](limen-interaction-api-ulimen-inventory-component.md) | List implementation; owns the local registries, the capacity and the replicated array. |
 [`FItemRegistry`](limen-interaction-api-fitem-registry.md) | Local bucket of instances for one exact item class. |
 [`FLimenReplicatedInventoryArray`](limen-interaction-api-flimen-replicated-inventory-array.md) | Fast array that mirrors membership to clients. |
 [`FLimenReplicatedInventoryItem`](limen-interaction-api-flimen-replicated-inventory-item.md) | One replicated entry: item class, weak actor reference and the locally applied actor. |
 [`ILimenInventoryItem`](limen-interaction-api-ilimen-inventory-item.md) | Contract every stored item actor implements. |
 [`ULimenInventoryWidget`](limen-interaction-api-ulimen-inventory-widget.md) | Abstract menu widget that holds a reference to a bound inventory. |
 [`ULimenItemWidget`](limen-interaction-api-ulimen-item-widget.md) | Base widget that displays one `ALimenItemBase`. |
 [`ULimenItemSelectionWidget`](limen-interaction-api-ulimen-item-selection-widget.md) | Menu widget that presents item classes and reports a selected item. |

Items are passed as `FItemScriptInterface`, an alias for `TScriptInterface<ILimenInventoryItem>`.

### Settings

Property | Default | Meaning |
:--- | :--- | :--- |
`bLimitedSize` | `false` | Enforce `InventorySize`. |
`InventorySize` | `0` | Maximum number of item units (`uint16`). Copied to the replicated capacity in `InitializeComponent`. |
`StartingItems` | Empty | Item actor classes spawned on the authority at initialization. |

All three are protected `EditDefaultsOnly` properties.

### Delegates

All are native multicast delegates; Blueprint cannot bind them.

Delegate | Signature | When it fires |
:--- | :--- | :--- |
`OnItemAdded` | item | Once per added instance. |
`OnItemRemoved` | item | Once per removed instance. |
`OnItemUpdated` | item | Once per added **and** per removed instance, directly after `OnItemAdded` / `OnItemRemoved`. It does not report in-place changes such as a new quantity. |
`OnInventoryUpdated` | inventory | After each per-instance addition or removal. |
`OnInventoryRefreshed` | inventory | At the end of `LoadInventory`. |
`OnItemFailedToAdd` | item | When `AddItem` rejects a non-null item, or cannot spawn every copy of a stack. |

## Lifecycle & Data Flow

### Initialization

1. The constructor enables replication and sets `bWantsInitializeComponent`.
2. `InitializeComponent` links the fast array to the component and copies `InventorySize` into the replicated capacity.
3. On the authority it then spawns each `StartingItems` class and calls `AddItem`. This happens before `BeginPlay`. An item rejected by `AddItem` (for example for capacity) remains spawned in the world.

The spawn call passes only the class. The code builds `FActorSpawnParameters` with `AlwaysSpawn` but does not pass them to `SpawnActor`, so starting items are spawned without a transform and with their class's default collision handling. A failed spawn triggers `ensureAlways` and is skipped.

<!-- BUG: ULimenInventoryComponent::InitializeComponent builds AlwaysSpawn FActorSpawnParameters but never passes them to SpawnActor. -->

### Runtime Execution

#### Adding

`CanAddItem` requires all of the following:

* a non-null item that is not already registered in this component;
* a quantity greater than 0 that fits the capacity;
* for quantities above 1, a valid world and an `ALimenItemBase`.

`AddItem` then:

1. If `CanAddItem` fails, broadcasts `OnItemFailedToAdd` (only for a non-null item) and returns `false`.
2. Spawns `Quantity - 1` additional actors of the same class, using the item as spawn template and its owner as owner, each with quantity 1. If not all can be spawned, the copies are destroyed, `OnItemFailedToAdd` is broadcast and the call returns `false`.
3. Sets the original's quantity to 1 and adds all instances to the class registry, copies first and the original last.
4. For each instance, in this order: on the authority appends a replicated entry; updates the load; calls the virtual `ItemAdded`; broadcasts `OnItemAdded`, `OnItemUpdated` and `OnInventoryUpdated`.

Because every instance is registered before step 4, the load already includes the whole stack during the first notification.

An already registered item counts as a rejection, so `OnItemFailedToAdd` can deliver an item that is still in the inventory.

`AddItems` calls `AddItem` for each element and returns the number of successful calls, not the number of units.

#### Removing and querying

Call | Result |
:--- | :--- |
`GetItem(Class)` | Removes and returns one instance of the class or a subclass; takes the **last** one in the first non-empty matching bucket. |
`GetItem(Item)` | Removes that exact instance; returns `false` if absent. |
`GetItem<T>()` | Same as `GetItem(T::StaticClass())`, cast to `T*`; `nullptr` if nothing matches. |
`GetItems(Class)` | Removes all instances of the class and subclasses. |
`GetItems<T>()` | Same, returned as `TArray<T*>`. |
`GetItems(Class, Count)` | Removes up to `Count` instances; returns nothing if `Count <= 0`. |
`GetItems(Items)` | Removes the listed instances and returns the count. |
`GetItems()` | Removes everything. |
`PeekItem(Class)` / `PeekItem<T>()` | Returns the **first** matching instance without removing it. |
`PeekItems(...)` / `PeekItems<T>()` | Non-removing versions; `PeekItems()` returns all. |
`ContainsItem(Item)` | Exact instance test. |
`CanAddItems(Items)` | Counts items that pass `CanAddItem` individually; capacity is not accumulated. |
`IsEmpty()` / `IsFull()` | Based on the current load. An unlimited inventory is full only at `MAX_uint16`. |
`HasCapacity(Extra)` | Rejects negative values and `uint16` overflow, then checks the limit. |

Each removed instance goes through the same sequence: on the authority the replicated entry is removed; the load is updated; then `ItemRemoved`, `OnItemRemoved`, `OnItemUpdated` and `OnInventoryUpdated` run. The bulk `GetItems` overloads that take a class, or nothing, detach all instances before the first notification.

Buckets are ordered by when their class was first added and are kept after they become empty. Because `PeekItem` and `GetItem` pick from opposite ends, they can return different instances of the same class.

#### Load and save

* `LoadInventory(Classes)` removes all current items (with removal notifications). For each class that is non-null, non-abstract and implements the item interface, it reuses a previous instance of exactly that class or spawns one (`AlwaysSpawn`), sets its quantity to 1 and calls `AddItem`. Other classes are skipped silently. It broadcasts `OnInventoryRefreshed` and returns the loaded instances.
  * If `AddItem` rejects a newly spawned actor, the actor is destroyed **after** `OnItemFailedToAdd` has been broadcast with it.
  * Previous actors that are not reused, including rejected ones, are **not** destroyed.
* `SaveInventory()` returns the current instances. It does not serialize anything; persisting the classes is up to the caller.

#### Replication

The fast array, the capacity and the load are push-model replicated properties sent to all connections.

1. The authority adds or removes a fast-array entry (item class plus weak actor reference).
2. On a client (owner without authority), the entry's add and change callbacks apply it once the actor reference resolves. `PostReplicatedReceive` also retries every entry after each receive; `AppliedItem` makes repeated application a no-op. Capacity is not checked, and the normal add delegates fire once. If the client already contains the item, no notification is sent.
3. If an entry starts referring to a different actor, the previously applied one is removed first.
4. `PreReplicatedRemove` removes the instance that the client previously applied, using the locally held `AppliedItem` rather than the replicated weak reference. <!-- TODO: verify removal when garbage collection has already cleared references to a destroyed item actor. -->

`OnInventoryRefreshed` is not reproduced on clients; they only see the resulting removals and additions.

### Widgets

* `ULimenInventoryWidget::BindInventory` stores the component and calls the Blueprint event `InventoryBound`; the protected `GetBoundInventory` returns it. It does not subscribe to inventory delegates. `OnItemActionRequested` is a Blueprint-assignable and callable dispatcher that the module's C++ never broadcasts.
* `ULimenItemWidget::BindItem` stores the item weakly. It calls the virtual C++ hook `ItemBound` immediately if the widget is constructed; otherwise the first `NativeConstruct` calls it. The base hook is empty, so overriding it is optional.
* `ULimenItemSelectionWidget::SetAvailableItemOptions` stores the classes and calls the Blueprint event `AvailableItemsUpdated`. `NotifyItemSelected` broadcasts `OnItemSelected`. Neither touches an inventory.

### Teardown

The component does not override `EndPlay` or `UninitializeComponent`. Destroying it or its owner does not destroy stored item actors and fires no removal delegates. Drop, transfer or destroy the items yourself if they must not outlive the owner.

## Decoupling & Extension Points

* Program against `ILimenInventory` to support both list and grid inventories.
* Override the protected `ItemAdded` / `ItemRemoved` hooks. Unlike delegates bound in `BeginPlay`, they also run for starting items.
* Override `CanAddItem` to add rules such as weight or tag filters. A `false` result makes `AddItem` broadcast `OnItemFailedToAdd`.
* Feed `ULimenInventoryWidget` from a C++ subclass that binds the native delegates.

## Limitations & Edge Cases

* **No authority checks on mutations.** Calling `AddItem` or `Get*` on a client changes only that client's copy and can diverge from the server. An item removed locally is not re-applied by the existing replicated entry. Call mutations on the server.
* **Client load can lag behind contents.** The load is replicated and also recalculated from the local registries, so while item references are unresolved `IsEmpty()` or `IsFull()` can disagree with `PeekItems()`.
* **Removing during stack notifications.** If a listener removes a not-yet-notified instance of a stack from within an add notification, `AddItem` still appends a replicated entry for it afterwards.
  <!-- BUG: ULimenInventoryComponent::AddItem can replicate a stack instance that a listener already removed during the notification loop. -->
* **Single-inventory membership is not enforced.** `CanAddItem` only checks this component. Remove an item from its old inventory before adding it elsewhere.
* **Name hiding.** The component's overrides hide the interface's templates (`GetItem<T>()`, `GetItems<T>()`, `PeekItem<T>()`, `PeekItems<T>()`); call them through an `ILimenInventory` reference or pointer.
* **Overload ambiguity.** `GetItem` has both a class and an instance overload, and a raw `UClass*` converts to either. Store the class in a `TSubclassOf<AActor>` variable first, or use `GetItem<T>()`.
* **Destroyed items** are not removed automatically. Remove an item before destroying it.
* **Replicated items.** Item actors must replicate for clients to resolve them. Until then the client's view is incomplete.
* The UInterface wrapper `ULimenInventory` is declared without `LIMENINTERACTION_API`.
  <!-- TODO: verify that casting to ILimenInventory links from other modules. -->

## Related

* [Quick Start: Inventory](limen-interaction-quickstart-inventory.md)
* [Items and Item Actions](limen-interaction-system-items.md)
* [Module Overview](limen-interaction-module-overview.md)
