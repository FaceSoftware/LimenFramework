# FLimenUpgradeArray

 | |
 :--- | :--- |
 **Module** | `LimenUpgrades` |
 **Header** | `#include "Components/LimenUpgradeShopComponent.h"` |
 **Inherits** | `FFastArraySerializer` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FLimenUpgradeArray` is the fast-array replication container used by `ULimenUpgradeShopComponent` to synchronize its current limited offer entries. It derives from Unreal's `FFastArraySerializer`, exposing an array of `FLimenUpgradeArrayItem` records and implementing the serializer's delta-serialization entry point.

The shop mutates this array on the authority, marks the array and individual entries dirty, and registers the container as replicated state. Consumers typically interact with the shop's offer classes rather than constructing this transport struct directly.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Items` | `TArray<FLimenUpgradeArrayItem>` | Empty | `UPROPERTY()` | Serialized entries representing the current upgrade offers. The shop clears and repopulates it during generation. |

## Functions

### `FLimenUpgradeArray`
```cpp
FLimenUpgradeArray() = default;
```
* **Specifiers:** C++ default constructor.
* **Parameters:** None.
* **Returns:** An empty fast-array container.
* **Behavior:** Uses default member/base initialization; it does not add entries or perform replication work.

### `NetDeltaSerialize`
```cpp
bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms);
```
* **Specifiers:** C++ serializer method.
* **Parameters:** `DeltaParms` — Unreal fast-array delta serialization parameters.
* **Returns:** The result of `FastArrayDeltaSerialize` for `Items` and this serializer instance.
* **Behavior:** Delegates item delta serialization to `FastArrayDeltaSerialize<FLimenUpgradeArrayItem, FLimenUpgradeArray>()`, allowing Unreal to transmit fast-array changes rather than treating the offer list as a single undifferentiated array.

## Lifecycle & Usage Notes

- `ULimenUpgradeShopComponent` owns and marks this container's replicated entries dirty. The struct itself does not choose offers or notify the component's delegate.
- The header declares `DECLARE_STRUCT_OPS_TYPE_TRAITS(FLimenUpgradeArray)` after the struct so Unreal can use the custom `NetDeltaSerialize()` implementation.
- Each element is a class reference in an `FLimenUpgradeArrayItem`; no upgrade instance ownership or lifetime is established by this container.

## Related
* [Upgrade Shop System](limen-upgrades-system-upgrade-shop.md)
* [Upgrade Shop Quick Start](limen-upgrades-quickstart-upgrade-shop.md)
* [Shop Component API](limen-upgrades-api-ulimen-upgrade-shop-component.md)
* [FLimenUpgradeArrayItem API](limen-upgrades-api-flimen-upgrade-array-item.md)