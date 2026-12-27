# FLimenReplicatedInventoryArray

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/ReplicatedInventoryData.h"` |
 **Inherits** | `FFastArraySerializer` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

This Fast Array serializer carries the replicated item entries for `ULimenInventoryComponent`. It provides a weak reference back to the owning component so entry callbacks can reconcile client-local inventory state. The serializer sends array deltas rather than treating the entire item list as an opaque replacement.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Items` | `TArray<FLimenReplicatedInventoryItem>` | Empty | `UPROPERTY()` | Fast Array entries for inventory item actors. |
 `OwnerInventory` | `TWeakObjectPtr<ULimenInventoryComponent>` | Unset | `UPROPERTY()` | Component context consumed by entry callbacks and post-receive reconciliation. |

## Functions

### `NetDeltaSerialize`
```cpp
bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms);
```
* **Specifiers:** C++ only; Fast Array trait registered
* **Parameters:** `DeltaParms` — Network delta serialization context.
* **Returns:** The result of `FastArrayDeltaSerialize`.
* **Behavior:** Serializes changed `FLimenReplicatedInventoryItem` entries using this array as the serializer context.

### Replicated array callbacks
```cpp
void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);
void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);
void PostReplicatedReceive(const FFastArraySerializer::FPostReplicatedReceiveParameters& Parameters);
```
* **Specifiers:** Fast Array callbacks
* **Parameters:** The index callbacks receive the changed index view and final array size; `Parameters` is the receive-pass context.
* **Returns:** Nothing.
* **Behavior:** The remove/add/change array-level callbacks are empty. After a receive pass, `PostReplicatedReceive` invokes `PostReplicatedAdd(*this)` for each entry, allowing entry logic to reconcile the client inventory.

## Lifecycle & Usage Notes

`ULimenInventoryComponent::InitializeComponent` sets `OwnerInventory` to itself before runtime replication. The owning component marks the array dirty on authoritative mutations. Entry callbacks avoid applying list changes on authority because the server already mutated the local inventory.

## Related
* [Inventory](limen-interaction-system-inventory.md)
* [FLimenReplicatedInventoryItem](limen-interaction-api-flimen-replicated-inventory-item.md)
* [ULimenInventoryComponent](limen-interaction-api-ulimen-inventory-component.md)