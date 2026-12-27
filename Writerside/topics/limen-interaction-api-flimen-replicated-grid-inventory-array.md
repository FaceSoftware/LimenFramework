# FLimenReplicatedGridInventoryArray

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/LimenGridInventoryComponent.h"` |
 **Inherits** | `FFastArraySerializer` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

This Fast Array serializer replicates item placements for a grid inventory and retains a weak link to the owning component. After the engine applies a receive pass, it reconciles client-local item positions, removing all moving items before re-adding them so swaps do not collide, and then retries entries that could not be placed during the move pass.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Items` | `TArray<FLimenReplicatedGridInventoryItem>` | Empty | `UPROPERTY()` | Fast Array entries for grid item actors and placements. |
 `OwnerInventory` | `TWeakObjectPtr<ULimenGridInventoryComponent>` | Unset | `UPROPERTY()` | Grid component used by receive reconciliation. |

## Functions

### `NetDeltaSerialize`
```cpp
bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms);
```
* **Specifiers:** C++ only; Fast Array trait registered
* **Parameters:** `DeltaParms` — Network delta serialization context.
* **Returns:** The result of `FastArrayDeltaSerialize`.
* **Behavior:** Serializes changed grid item entries with the current array as serializer context.

### Replicated array callbacks
```cpp
void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);
void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);
void PostReplicatedReceive(const FFastArraySerializer::FPostReplicatedReceiveParameters& Parameters);
```
* **Specifiers:** Fast Array callbacks
* **Parameters:** Index views/final size for array mutation callbacks; `Parameters` for the receive pass.
* **Returns:** Nothing.
* **Behavior:** The remove/add/change callbacks are empty. On a non-authority receive, `PostReplicatedReceive` finds entries whose existing local coordinates or rotation differ, removes those items and records their former cell state, then attempts all new placements. It broadcasts move notifications for successful placements and removal notifications when a move fails. A final pass calls each entry's add callback, allowing deferred/failed item additions to retry.

## Lifecycle & Usage Notes

The grid component assigns `OwnerInventory` during initialization. The reconciliation callbacks run on clients; server-side layout updates are performed by component methods and recorded in the Fast Array. Index views supplied to callbacks are valid only for the callback duration.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [FLimenReplicatedGridInventoryItem](limen-interaction-api-flimen-replicated-grid-inventory-item.md)
* [ULimenGridInventoryComponent](limen-interaction-api-ulimen-grid-inventory-component.md)