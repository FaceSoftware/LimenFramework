# ILimenInventory

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Interfaces/LimenInventory.h"` |
 **Inherits** | None |
 **Reflection** | `UINTERFACE()` wrapper `ULimenInventory`; C++ interface `ILimenInventory` |

## Purpose & Role

`ILimenInventory` is the C++ contract for a collection that stores `ILimenInventoryItem` instances. It standardizes add, remove, peek, capacity and change-event access without prescribing storage layout. `ULimenInventoryComponent` and `ULimenGridInventoryComponent` implement it with different capacity and placement rules; `ULimenSlotInventoryComponent` is a separate named-slot API and does not implement this interface.

## Properties

The interface declares no data members. It defines these public type aliases:

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `IItemInterface` | `ILimenInventoryItem` | — | `using` alias | C++ inventory-item interface type. |
 `UItemInterface` | `ULimenInventoryItem` | — | `using` alias | UObject reflection wrapper corresponding to the item interface. |
 `FItemScriptInterface` | `TScriptInterface<IItemInterface>` | — | `using` alias | Script-interface wrapper used in all item collections. |
 `ABaseItemClass` | `AActor` | — | `using` alias | Actor base used by class-filter arguments. |

## Functions

### Inventory delegate accessors
```cpp
virtual FInventoryUpdate& GetOnInventoryUpdated() = 0;
virtual FInventoryUpdate& GetOnInventoryRefreshed() = 0;
virtual FInventoryItemUpdate& GetOnItemFailedToAdd() = 0;
virtual FInventoryItemUpdate& GetOnItemAdded() = 0;
virtual FInventoryItemUpdate& GetOnItemRemoved() = 0;
virtual FInventoryItemUpdate& GetOnItemUpdated() = 0;
```
* **Specifiers:** Pure virtual C++ interface methods
* **Parameters:** None.
* **Returns:** Mutable references to the implementation's inventory/item multicast delegates.
* **Behavior:** The contract exposes whole-inventory updated/refreshed events and item failed/added/removed/updated events. Implementations define the exact broadcast timing; see the concrete component API pages.

### `AddItem` / `AddItems`
```cpp
virtual bool AddItem(const FItemScriptInterface& NewItem) = 0;
virtual int32 AddItems(const TArray<FItemScriptInterface>& NewItems) = 0;
```
* **Specifiers:** Pure virtual C++ interface methods
* **Parameters:** `NewItem` / `NewItems` — Item interface(s) to add.
* **Returns:** Whether one item was added, or the number added from the array.
* **Behavior:** Implementations decide capacity, stacking and invalid-item policy. The interface itself imposes no quantity range or null behavior.

### `GetItem`
```cpp
virtual FItemScriptInterface GetItem(const TSubclassOf<ABaseItemClass>& ItemClass) = 0;
virtual bool GetItem(const FItemScriptInterface& Item) = 0;
template<typename T> T* GetItem();
```
* **Specifiers:** Two pure virtual methods and a C++ template helper
* **Parameters:** `ItemClass` — Actor class to retrieve; `Item` — Exact interface instance; `T` — `AActor`-derived type for the helper.
* **Returns:** Removed interface, removal status, or a cast pointer (`nullptr` if absent or cast fails).
* **Behavior:** The template requests `T::StaticClass()` through the virtual class overload and casts the returned object's UObject. It has a compile-time assertion that `T` derives from `AActor`.

### `GetItems`
```cpp
virtual TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& ItemsClass) = 0;
virtual TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& ItemsClass, int32 Count) = 0;
virtual int32 GetItems(const TArray<FItemScriptInterface>& Items) = 0;
virtual TArray<FItemScriptInterface> GetItems() = 0;
template<typename T> TArray<T*> GetItems();
```
* **Specifiers:** Four pure virtual methods and a C++ template helper
* **Parameters:** `ItemsClass` — Actor-class filter; `Count` — Requested count; `Items` — Exact instances; `T` — Actor-derived class for typed retrieval.
* **Returns:** Removed interfaces/count or a typed actor pointer array.
* **Behavior:** The template asks the implementation to remove all entries of `T::StaticClass()`, then casts successful objects into the return array. The template's compile-time check requires `T` derive from `AActor`.

### `PeekItem` / `PeekItems`
```cpp
virtual FItemScriptInterface PeekItem(const TSubclassOf<ABaseItemClass>& ItemClass) const = 0;
template<typename T> T* PeekItem() const;
virtual TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemClass) const = 0;
virtual TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemClass, int32 Count) const = 0;
virtual TArray<FItemScriptInterface> PeekItems() const = 0;
template<typename T> TArray<T*> PeekItems() const;
```
* **Specifiers:** Pure virtual C++ methods and C++ template helpers
* **Parameters:** `ItemClass` — Actor-class filter; `Count` — Maximum results; `T` — Actor-derived class for typed lookup.
* **Returns:** Matching item interfaces/pointers without removal.
* **Behavior:** Typed helpers delegate to class-based lookup and cast returned objects, omitting failed casts. `T` must derive from `AActor`.

### Inventory state queries
```cpp
virtual bool ContainsItem(const FItemScriptInterface& Item) const = 0;
virtual bool CanAddItem(const FItemScriptInterface& Item) const = 0;
virtual int32 CanAddItems(const TArray<FItemScriptInterface>& Items) const = 0;
virtual bool IsEmpty() const = 0;
virtual bool IsFull() const = 0;
```
* **Specifiers:** Pure virtual C++ interface methods
* **Parameters:** `Item` — Item to find or test; `Items` — Candidates to evaluate.
* **Returns:** Whether the item exists/can be added, a feasible-item count, or empty/full state.
* **Behavior:** The contract does not define whether batch feasibility is cumulative; consult the concrete implementation documentation for that behavior.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `FInventoryItemUpdate` | `void(const TScriptInterface<ILimenInventoryItem>& Item)` | Delegate type for one item event; its use and broadcast condition depend on the implementation. |
 `FInventoryUpdate` | `void(const TScriptInterface<ILimenInventory>& Inventory)` | Delegate type for an inventory-wide event; its use and broadcast condition depend on the implementation. |

## Lifecycle & Usage Notes

This is a pure C++ interface with an Unreal `UINTERFACE` reflection wrapper; implement it on a UObject-derived class and provide all pure virtual methods. Query methods are const and do not imply thread safety. The interface does not specify replication or ownership policy.

## Related
* [Inventory](limen-interaction-system-inventory.md)
* [ULimenInventoryComponent](limen-interaction-api-ulimen-inventory-component.md)
* [ULimenGridInventoryComponent](limen-interaction-api-ulimen-grid-inventory-component.md)
* [ILimenInventoryItem](limen-interaction-api-ilimen-inventory-item.md)