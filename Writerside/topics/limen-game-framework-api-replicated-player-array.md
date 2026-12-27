# FReplicatedPlayerArray

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Header** | `#include "GameState/LimenGameStateBase.h"` |
 **Inherits** | `FFastArraySerializer` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FReplicatedPlayerArray` is the network-serialization container for the player registry owned by `ALimenGameStateBase`. It uses Unreal's fast-array delta serializer so changed entries, rather than an entire unchanged collection, are processed for replication. The game state marks individual additions dirty and the array dirty after removals, then rebuilds its local player list and broadcasts a membership-change event.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Items` | `TArray<FReplicatedPlayerArrayItem>` | Empty | `UPROPERTY()` | Fast-array entries included in delta serialization. Each entry contains a weak player-state reference. |

## Functions

### `NetDeltaSerialize`

```cpp
bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms);
```
* **Specifiers:** C++ only; used by `WithNetDeltaSerializer` struct traits.
* **Parameters:** `DeltaParms` — Unreal fast-array serialization state supplied by the replication system.
* **Returns:** Result returned by `FastArrayDeltaSerialize`.
* **Behavior:** Delegates serialization of `Items` and this serializer instance to `FastArrayDeltaSerialize<FReplicatedPlayerArrayItem, FReplicatedPlayerArray>`.

## Lifecycle & Usage Notes

This type is embedded as a private replicated property of `ALimenGameStateBase`; callers should update membership through that class rather than mutating `Items` directly. The owner calls `MarkItemDirty` after adding and `MarkArrayDirty` after removing. Unreal's declared struct-ops traits enable this type's `NetDeltaSerialize` implementation.

## Related
* [Player Registry System](limen-game-framework-system-player-registry.md)
* [Quick Start: Player Registry](limen-game-framework-quickstart-player-registry.md)
* [`FReplicatedPlayerArrayItem` API](limen-game-framework-api-replicated-player-array-item.md)
* [`ALimenGameStateBase` API](limen-game-framework-api-limen-game-state-base.md)