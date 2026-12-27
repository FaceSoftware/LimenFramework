# ULimenInventoryComponent

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/LimenInventoryComponent.h"` |
 **Inherits** | `UActorComponent`, `ILimenInventory` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenInventoryComponent` stores `ILimenInventoryItem` actor instances in a replicated inventory, grouping local entries by their exact actor class. It implements the common `ILimenInventory` contract, offers class-based add/remove/query operations and emits delegates for item and whole-inventory changes. The component does not destroy actors when they are removed; the caller decides how to handle returned item actors.

Capacity can be unbounded or limited by a configured item count. When an item interface reports a quantity greater than one, the component expands it into single-unit `ALimenItemBase` actors before registering each unit. Starting item classes are spawned on authority during initialization. Replicated Fast Array entries update client-side local registries and notifications.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `InventorySize` | `uint16` | `0` | `UPROPERTY(EditDefaultsOnly, Category="Invetory", meta=(ClampMin="0", EditCondition="bLimitedSize", EditConditionHides))` | Configured maximum number of item actors when limited capacity is enabled. |
 `bLimitedSize` | `bool` | `false` | `UPROPERTY(EditDefaultsOnly, Category="Invetory")` | Enables the `InventorySize` capacity limit. |
 `StartingItems` | `TArray<TSubclassOf<AActor>>` | Empty | `UPROPERTY(EditDefaultsOnly, Category="Invetory", meta=(MustImplement="/Script/LimenInteraction.LimenInventoryItem"))` | Item actor classes spawned and added by authority during component initialization. |
 `OnInventoryUpdated` | `FInventoryUpdate` | Empty multicast delegate | Public member | Broadcast after item add/remove operations change the inventory. |
 `OnInventoryRefreshed` | `FInventoryUpdate` | Empty multicast delegate | Public member | Broadcast by `LoadInventory` after the requested inventory has been loaded. |
 `OnItemFailedToAdd` | `FInventoryItemUpdate` | Empty multicast delegate | Public member | Broadcast when `AddItem` fails for a non-null input. |
 `OnItemAdded` | `FInventoryItemUpdate` | Empty multicast delegate | Public member | Broadcast for each item registered locally, including client replication application. |
 `OnItemRemoved` | `FInventoryItemUpdate` | Empty multicast delegate | Public member | Broadcast for each item removed locally, including client replication removal. |
 `OnItemUpdated` | `FInventoryItemUpdate` | Empty multicast delegate | Public member | Broadcast alongside item-added and item-removed notifications. |

## Functions

### `ULimenInventoryComponent`
```cpp
ULimenInventoryComponent();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** A replicated inventory component.
* **Behavior:** Enables replication and component initialization, and initializes configured and current size/load to zero with capacity limiting disabled.

### `GetLifetimeReplicatedProps`
```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** Override
* **Parameters:** `OutLifetimeProps` — Unreal replication-property output.
* **Returns:** Nothing.
* **Behavior:** Registers the replicated item Fast Array, current inventory size and current load with push-model/rep-notify settings.

### `InitializeComponent`
```cpp
virtual void InitializeComponent() override;
```
* **Specifiers:** Override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the base implementation, assigns the owning component to the Fast Array and copies `InventorySize` into the replicated current size. On authority, attempts to spawn each configured starting item class and add the instance. The implementation prepares `AlwaysSpawn` spawn parameters but calls `SpawnActor` without passing them, so the configured override is not applied.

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
* **Returns:** Mutable references to the corresponding component-owned multicast delegates.
* **Behavior:** Expose the same event objects as the public delegate members; they do not create or copy delegates.

### `AddItem` / `AddItems`
```cpp
bool AddItem(const FItemScriptInterface& NewItem) override;
int32 AddItems(const TArray<FItemScriptInterface>& NewItems) override;
```
* **Specifiers:** `ILimenInventory` overrides; C++ only
* **Parameters:** `NewItem` / `NewItems` — Item interface(s) to register.
* **Returns:** `AddItem` reports success; `AddItems` returns the number of inputs successfully added.
* **Behavior:** `AddItem` first checks `CanAddItem`. For quantities greater than one it spawns quantity-minus-one template copies, requires the full requested number to spawn, resets an `ALimenItemBase` source quantity to one, and adds each resulting single-unit instance to an exact-class registry. Failed copies are destroyed and failure is broadcast. `AddItems` calls `AddItem` sequentially and counts successful calls.

### `GetItem`
```cpp
FItemScriptInterface GetItem(const TSubclassOf<ABaseItemClass>& Class) override;
bool GetItem(const FItemScriptInterface& Item) override;
```
* **Specifiers:** `ILimenInventory` overrides; C++ only
* **Parameters:** `Class` — Base actor class whose matching entry should be removed; `Item` — Exact interface instance to remove.
* **Returns:** Class overload returns the removed interface or empty; instance overload reports whether it was removed.
* **Behavior:** The class overload searches matching class/subclass registries and pops one instance from the first non-empty match. The instance overload rejects missing objects and removes the exact instance from its exact-class registry. Successful removals invoke internal replication, count and event updates.

### `GetItems`
```cpp
TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& Class) override;
TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& ItemsClass, int32 Count) override;
int32 GetItems(const TArray<FItemScriptInterface>& Items) override;
TArray<FItemScriptInterface> GetItems() override;
```
* **Specifiers:** `ILimenInventory` overrides; C++ only
* **Parameters:** `Class`/`ItemsClass` — Requested actor class; `Count` — Maximum number to take; `Items` — Specific instances to remove.
* **Returns:** Removed interface arrays or count, as indicated by the overload.
* **Behavior:** Class-only removes every item in all matching registries. The count overload returns empty for non-positive counts and pops up to `Count`. The array overload attempts exact-instance removal for each input and counts successes. The parameterless overload drains every registry. Each removed instance is processed through the same internal notification and replication path.

### `PeekItem` / `PeekItems`
```cpp
FItemScriptInterface PeekItem(const TSubclassOf<ABaseItemClass>& ItemClass) const override;
TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemClass) const override;
TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemsClass, int32 Count) const override;
TArray<FItemScriptInterface> PeekItems() const override;
```
* **Specifiers:** `ILimenInventory` overrides; C++ only
* **Parameters:** `ItemClass`/`ItemsClass` — Requested actor class; `Count` — Maximum number returned.
* **Returns:** Matching item interface(s) without removing them.
* **Behavior:** `PeekItem` returns the first matching instance. Class-only `PeekItems` concatenates all matching registries. The count variant appends up to the requested count from matching registries. The parameterless overload returns a copy of every stored interface.

### Inventory queries
```cpp
bool ContainsItem(const FItemScriptInterface& Item) const override;
bool CanAddItem(const FItemScriptInterface& Item) const override;
int32 CanAddItems(const TArray<FItemScriptInterface>& Items) const override;
bool IsEmpty() const override;
bool IsFull() const override;
bool HasCapacity(const int32 ExtraDesiredSpace) const;
```
* **Specifiers:** `ILimenInventory` overrides plus C++ method
* **Parameters:** `Item` — Candidate or stored item; `Items` — Candidate list; `ExtraDesiredSpace` — Additional count to test.
* **Returns:** Membership, eligibility, count, empty/full or capacity status.
* **Behavior:** Membership checks the exact-class registry. `CanAddItem` rejects null, duplicate, non-positive quantity, insufficient capacity, and quantities above one unless the item is an `ALimenItemBase` and a world exists. `CanAddItems` sums independent `CanAddItem` results (see bug note). `IsEmpty` tests replicated load; `IsFull` compares load with limited capacity, or with `MAX_uint16` when unlimited. `HasCapacity` rejects negative or uint16-overflowing requests and otherwise checks the configured limit when enabled.

### `LoadInventory` / `SaveInventory`
```cpp
TArray<TScriptInterface<ILimenInventoryItem>> LoadInventory(const TArray<TSubclassOf<AActor>>& NewInventoryToLoad);
TArray<TScriptInterface<ILimenInventoryItem>> SaveInventory() const;
```
* **Specifiers:** C++ only
* **Parameters:** `NewInventoryToLoad` — Ordered actor class list to load.
* **Returns:** `LoadInventory` returns instances successfully loaded; `SaveInventory` returns the current item interfaces.
* **Behavior:** Loading first removes the current items into a temporary list, then for each valid, non-abstract inventory-item class reuses a not-yet-reused exact-class previous actor or spawns a new one. Base-item quantities are reset to one. Successful adds are returned; newly spawned actors that fail addition are destroyed. If no world is available, it returns after the initial removal without rebuilding or broadcasting `OnInventoryRefreshed`; otherwise it updates load and broadcasts that delegate after processing. Saving copies all registry item interfaces without mutation.

### `ItemAdded` / `ItemRemoved`
```cpp
virtual void ItemAdded(const TScriptInterface<ILimenInventoryItem>& NewItem);
virtual void ItemRemoved(const TScriptInterface<ILimenInventoryItem>& Item);
```
* **Specifiers:** Protected C++ virtual extension hooks
* **Parameters:** The item added or removed.
* **Returns:** Nothing.
* **Behavior:** Empty base hooks called after local registry/load updates and before the item and inventory delegates are broadcast.

### `ReplicateAddItem` / `ReplicateRemoveItem`
```cpp
void ReplicateAddItem(const TScriptInterface<ILimenInventoryItem>& NewItem);
void ReplicateRemoveItem(const TScriptInterface<ILimenInventoryItem>& Item);
```
* **Specifiers:** Protected C++ only
* **Parameters:** `NewItem` / `Item` — Interface whose actor is to be added to or removed from the replicated Fast Array.
* **Returns:** Nothing.
* **Behavior:** Both require a non-null item and authoritative owner. Addition appends and marks a new Fast Array entry dirty; removal finds the entry by actor pointer, removes it if present and marks the array dirty.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnInventoryUpdated` | `FInventoryUpdate(TScriptInterface<ILimenInventory> Inventory)` | After every locally processed item add/remove. |
 `OnInventoryRefreshed` | `FInventoryUpdate(TScriptInterface<ILimenInventory> Inventory)` | Once at the end of `LoadInventory`. |
 `OnItemFailedToAdd` | `FInventoryItemUpdate(TScriptInterface<ILimenInventoryItem> Item)` | When a non-null add fails eligibility or required quantity-copy spawning. |
 `OnItemAdded` | `FInventoryItemUpdate(TScriptInterface<ILimenInventoryItem> Item)` | For each item instance added locally or applied from replication. |
 `OnItemRemoved` | `FInventoryItemUpdate(TScriptInterface<ILimenInventoryItem> Item)` | For each item instance removed locally or removed by replication. |
 `OnItemUpdated` | `FInventoryItemUpdate(TScriptInterface<ILimenInventoryItem> Item)` | Alongside each added or removed item notification. |

## Lifecycle & Usage Notes

The component initializes its replication owner and capacity before play; starting items are spawned only by authority. Replicated item mutations should be performed by the server, while Fast Array callbacks apply corresponding local changes to clients. The component tracks item actor instances and does not automatically destroy them on removal. `LoadInventory` empties the existing inventory before rebuilding it, so callers should invoke it with a usable world and valid class list.

<!-- BUG: CanAddItems tests every candidate against the same current load instead of accumulating accepted quantities, so its result can overstate how many items fit. -->
<!-- BUG: InitializeComponent configures AlwaysSpawn parameters but does not pass them to SpawnActor for starting items. -->
<!-- BUG: LoadInventory clears the existing inventory before checking for a world; without one it returns with the inventory empty and emits no refresh event. -->

## Related
* [Inventory](limen-interaction-system-inventory.md)
* [Inventory Quick Start](limen-interaction-quickstart-inventory.md)
* [ILimenInventory](limen-interaction-api-ilimen-inventory.md)
* [FItemRegistry](limen-interaction-api-fitem-registry.md)
* [FLimenReplicatedInventoryArray](limen-interaction-api-flimen-replicated-inventory-array.md)