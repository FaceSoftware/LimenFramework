# FLimenReplicatedInventorySlot

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/ReplicatedInventoryData.h"` |
 **Inherits** | `FFastArraySerializerItem` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

This Fast Array entry represents one named slot and its assigned `ILimenSlotInventoryItem`. It is the network representation used by `FLimenReplicatedInventorySlotsArray`; local equality and hashing use slot name so the slot inventory can reconcile entries in a set.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `SlotName` | `FName` | `NAME_None` | `UPROPERTY()` | Name identifying the slot. |
 `Item` | `TScriptInterface<ILimenSlotInventoryItem>` | Empty interface | `UPROPERTY()` | Item currently assigned to the slot, or empty when unoccupied. |

## Functions

### `FLimenReplicatedInventorySlot`
```cpp
FLimenReplicatedInventorySlot();
explicit FLimenReplicatedInventorySlot(const FName& InSlotName);
```
* **Specifiers:** C++ constructors
* **Parameters:** `InSlotName` — Slot name for the named constructor.
* **Returns:** An empty or named entry.
* **Behavior:** The named constructor initializes `SlotName`; the item remains empty.

### Fast Array entry callbacks
```cpp
void PreReplicatedRemove(const FLimenReplicatedInventorySlotsArray& InArraySerializer);
void PostReplicatedAdd(const FLimenReplicatedInventorySlotsArray& InArraySerializer);
void PostReplicatedChange(const FLimenReplicatedInventorySlotsArray& InArraySerializer);
```
* **Specifiers:** Fast Array callbacks
* **Parameters:** `InArraySerializer` — Owning replicated slot array.
* **Returns:** Nothing.
* **Behavior:** These entry-level callbacks are empty in the implementation. The array-level callbacks notify the slot inventory instead.

### `GetDebugString`
```cpp
FString GetDebugString();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The constant string `"FLimenReplicatedInventorySlot"`.
* **Behavior:** Supplies a diagnostic label without including the slot name or item.

### Equality operators
```cpp
bool operator==(const FName& InSlotName) const;
bool operator==(const FLimenReplicatedInventorySlot& Other) const;
bool operator==(const TScriptInterface<ILimenSlotInventoryItem>& InItem) const;
```
* **Specifiers:** C++ operators
* **Parameters:** A slot name, another entry, or an item interface.
* **Returns:** Name comparison for the first two overloads; interface equality against `Item` for the item overload.
* **Behavior:** The generated hash uses `SlotName`, matching the primary key semantics for slot lookup.

## Lifecycle & Usage Notes

The slot inventory's local `ReplicatedSlotsSet` is updated through the containing array's callbacks. An entry callback itself does not mutate inventory state; rely on `FLimenReplicatedInventorySlotsArray` notifications.

## Related
* [Slot Inventory](limen-interaction-system-slot-inventory.md)
* [FLimenReplicatedInventorySlotsArray](limen-interaction-api-flimen-replicated-inventory-slots-array.md)
* [ULimenSlotInventoryComponent](limen-interaction-api-ulimen-slot-inventory-component.md)