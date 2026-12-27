# FLimenReplicatedInventoryItem

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/ReplicatedInventoryData.h"` |
 **Inherits** | `FFastArraySerializerItem` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

This Fast Array entry represents one item actor in a replicated `ULimenInventoryComponent`. The class and actor references describe the networked entry; `AppliedItem` tracks whether the local receiving inventory has already applied that actor to its own registry. The callbacks synchronize the client-side inventory list and fire its inventory delegates.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ItemClass` | `TSoftClassPtr<AActor>` | Null soft class | `UPROPERTY()` | Actor class represented by this entry. |
 `ItemInstance` | `TWeakObjectPtr<AActor>` | Unset | `UPROPERTY()` | Runtime item actor associated with the entry when available. |
 `AppliedItem` | `TObjectPtr<AActor>` | Null | `UPROPERTY(NotReplicated, Transient)` | Client-local item actor already applied to the owning inventory; never transmitted. |

## Functions

### `FLimenReplicatedInventoryItem`
```cpp
explicit FLimenReplicatedInventoryItem(AActor* InItem);
FLimenReplicatedInventoryItem();
```
* **Specifiers:** C++ constructors
* **Parameters:** `InItem` — Required item actor for the populated constructor; checked non-null.
* **Returns:** A populated entry or empty entry.
* **Behavior:** The populated constructor stores the actor's class and weak instance pointer. The default constructor leaves data empty.

### `PreReplicatedRemove`
```cpp
void PreReplicatedRemove(const FLimenReplicatedInventoryArray& InArraySerializer);
```
* **Specifiers:** Fast Array callback
* **Parameters:** `InArraySerializer` — Owning array and inventory context.
* **Returns:** Nothing.
* **Behavior:** If a client inventory and applied item exist, removes that item from the receiving inventory through `GetItem`; then clears `AppliedItem`.

### `PostReplicatedAdd` / `PostReplicatedChange`
```cpp
void PostReplicatedAdd(const FLimenReplicatedInventoryArray& InArraySerializer);
void PostReplicatedChange(const FLimenReplicatedInventoryArray& InArraySerializer);
```
* **Specifiers:** Fast Array callbacks
* **Parameters:** `InArraySerializer` — Owning array and inventory context.
* **Returns:** Nothing.
* **Behavior:** Add processing only applies on a non-authority owner with a valid item instance. It avoids a duplicate already-applied actor, constructs an inventory-item interface, records the local applied pointer, and if absent from the inventory adds it to the registry and invokes the inventory's item-added notifications. Change processing delegates to add processing.

### `GetDebugString`
```cpp
FString GetDebugString();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The item actor name when valid, otherwise `"Invalid Item"`.
* **Behavior:** Produces the Fast Array diagnostic string.

## Lifecycle & Usage Notes

The entry belongs to a `FLimenReplicatedInventoryArray`, whose post-receive callback replays `PostReplicatedAdd` for every item. The local pointer is cleared after removal so stale client application state is not retained.

## Related
* [Inventory](limen-interaction-system-inventory.md)
* [FLimenReplicatedInventoryArray](limen-interaction-api-flimen-replicated-inventory-array.md)
* [ULimenInventoryComponent](limen-interaction-api-ulimen-inventory-component.md)