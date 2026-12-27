# FReplicatedItemActionList

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Items/LimenItemBase.h"` |
 **Inherits** | `FFastArraySerializer` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

This Fast Array serializer stores the action entries associated with one item actor. `ALimenItemBase` replicates it and creates entries for configured action classes during authoritative component initialization. The array uses Unreal's Fast Array delta serialization, while its array-level callbacks are currently no-ops.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Items` | `TArray<FReplicatedItemAction>` | Empty | `UPROPERTY()` | Action/item pairs belonging to the item actor. |

## Functions

### `NetDeltaSerialize`
```cpp
bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms);
```
* **Specifiers:** C++ only; Fast Array trait registered
* **Parameters:** `DeltaParms` — Network delta serialization context.
* **Returns:** Result of `FastArrayDeltaSerialize`.
* **Behavior:** Serializes the `Items` array as delta updates using this serializer instance.

### Replicated array callbacks
```cpp
void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);
void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);
```
* **Specifiers:** Fast Array callbacks
* **Parameters:** Index view for the affected entries and the final array size.
* **Returns:** Nothing.
* **Behavior:** All callbacks are empty. Entry-level callbacks are also empty, so this serializer only transports action UObject references.

## Lifecycle & Usage Notes

The item owns this array and registers it for replication. It is not independently initialized or reconciled by an owner pointer.

## Related
* [Items and Item Actions](limen-interaction-system-items.md)
* [FReplicatedItemAction](limen-interaction-api-freplicated-item-action.md)
* [ALimenItemBase](limen-interaction-api-alimen-item-base.md)