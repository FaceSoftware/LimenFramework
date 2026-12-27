# FLimenReplicatedInventorySlotsArray

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/ReplicatedInventoryData.h"` |
 **Inherits** | `FFastArraySerializer` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

This Fast Array serializer replicates the runtime named slots managed by `ULimenSlotInventoryComponent`. Its owner pointer lets replication callbacks translate array mutations into the component's local slot-created, slot-removed and slot-item-updated events.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Items` | `TArray<FLimenReplicatedInventorySlot>` | Empty | `UPROPERTY()` | Replicated named-slot entries. |
 `Owner` | `TWeakObjectPtr<ULimenSlotInventoryComponent>` | Unset | `UPROPERTY()` | Component that receives callback notifications. |

## Functions

### `NetDeltaSerialize`
```cpp
bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms);
```
* **Specifiers:** C++ only; Fast Array trait registered
* **Parameters:** `DeltaParms` — Network delta serialization context.
* **Returns:** The result of `FastArrayDeltaSerialize`.
* **Behavior:** Serializes changed `FLimenReplicatedInventorySlot` entries using this array as context.

### Replicated array callbacks
```cpp
void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);
void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);
void PostReplicatedReceive(const FFastArraySerializer::FPostReplicatedReceiveParameters& Parameters);
```
* **Specifiers:** Fast Array callbacks
* **Parameters:** The corresponding changed-index view and final size, or receive-pass parameters.
* **Returns:** Nothing.
* **Behavior:** If `Owner` is valid, removal calls `SlotRemoved` for each removed name; addition calls `SlotAdded` then `SlotItemUpdated` for each new entry; changes call `SlotItemUpdated` with the changed item. After a receive pass, the callback walks every current entry and reapplies both slot-added and item-updated notifications, allowing local state to reconcile.

## Lifecycle & Usage Notes

`ULimenSlotInventoryComponent::CreateSlots` assigns itself as `Owner` before authoritative slot initialization. Component-side mutations dirty the Fast Array; callback index views are only valid during their callback.

## Related
* [Slot Inventory](limen-interaction-system-slot-inventory.md)
* [FLimenReplicatedInventorySlot](limen-interaction-api-flimen-replicated-inventory-slot.md)
* [ULimenSlotInventoryComponent](limen-interaction-api-ulimen-slot-inventory-component.md)