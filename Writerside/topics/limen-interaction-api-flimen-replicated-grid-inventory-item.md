# FLimenReplicatedGridInventoryItem

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/LimenGridInventoryComponent.h"` |
 **Inherits** | `FFastArraySerializerItem` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

This Fast Array item carries an actor's grid placement to clients: item class/instance, root coordinate and rotation. Its callbacks apply or remove the actor from the client-side grid inventory. `AppliedItem` is local bookkeeping, and `InventoryCellData` is a serialized cell field that the current constructor/callback implementation does not populate or consume.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ItemClass` | `TSoftClassPtr<AActor>` | Null soft class | `UPROPERTY()` | Class of the item represented by this entry. |
 `ItemInstance` | `TWeakObjectPtr<AActor>` | Unset | `UPROPERTY()` | Runtime item actor. |
 `InventoryCellData` | `FGridInventoryCell` | Empty cell | `UPROPERTY()` | Cell data field carried in the reflected record; current implementation does not use it to synchronize the grid. |
 `Coordinates` | `FIntVector2` | `(0,0)` | `UPROPERTY()` | Root cell coordinate for the actor. |
 `bRotated` | `bool` | Default-initialized | `UPROPERTY()` | Whether the item footprint is rotated. |
 `AppliedItem` | `TObjectPtr<AActor>` | Null | `UPROPERTY(NotReplicated, Transient)` | Client-local item actor currently applied to the inventory. |

## Functions

### `FLimenReplicatedGridInventoryItem`
```cpp
explicit FLimenReplicatedGridInventoryItem(AActor* InItem, const FIntVector2& InCoordinates, bool bInRotated);
FLimenReplicatedGridInventoryItem();
```
* **Specifiers:** C++ constructors
* **Parameters:** `InItem` — Required non-null actor; `InCoordinates` — Root coordinate; `bInRotated` — Placement orientation.
* **Returns:** A populated entry or empty entry.
* **Behavior:** The populated constructor stores class, weak actor, coordinate and rotation; `InventoryCellData` remains default. The empty constructor initializes rotation false.

### `PreReplicatedRemove`
```cpp
void PreReplicatedRemove(const FLimenReplicatedGridInventoryArray& InArraySerializer);
```
* **Specifiers:** Fast Array callback
* **Parameters:** `InArraySerializer` — Owning array and inventory context.
* **Returns:** Nothing.
* **Behavior:** On a non-authority client with a valid owner and applied actor, removes that interface from the local inventory. It then clears `AppliedItem`.

### `PostReplicatedAdd` / `PostReplicatedChange`
```cpp
void PostReplicatedAdd(const FLimenReplicatedGridInventoryArray& InArraySerializer);
void PostReplicatedChange(const FLimenReplicatedGridInventoryArray& InArraySerializer);
```
* **Specifiers:** Fast Array callbacks
* **Parameters:** `InArraySerializer` — Owning array and inventory context.
* **Returns:** Nothing.
* **Behavior:** Add processing only runs on a valid non-authority owner with a live item actor. If this entry is not already applied, it removes old applied state, wraps the actor as an inventory item and attempts to add it at the replicated coordinate/rotation. A failed add leaves `AppliedItem` empty so a later receive can retry. Change processing delegates to add processing.

### `GetDebugString`
```cpp
FString GetDebugString();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Item actor name or `"Invalid Item"`.
* **Behavior:** Returns a diagnostic label for Fast Array logging.

## Lifecycle & Usage Notes

`FLimenReplicatedGridInventoryArray::PostReplicatedReceive` reconciles moved entries and then calls each entry's add callback. The entry's applied pointer is cleared on removal and set only after successful local placement. The owning inventory's replication mutation helpers assert that they are called on authority.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [FLimenReplicatedGridInventoryArray](limen-interaction-api-flimen-replicated-grid-inventory-array.md)
* [ULimenGridInventoryComponent](limen-interaction-api-ulimen-grid-inventory-component.md)