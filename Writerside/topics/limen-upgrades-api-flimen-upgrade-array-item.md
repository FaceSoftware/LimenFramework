# FLimenUpgradeArrayItem

 | |
 :--- | :--- |
 **Module** | `LimenUpgrades` |
 **Header** | `#include "Components/LimenUpgradeShopComponent.h"` |
 **Inherits** | `FFastArraySerializerItem` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FLimenUpgradeArrayItem` is one replicated fast-array record in the shop's current offers. It contains a `TSubclassOf<ULimenUpgrade>` rather than an upgrade object, so it identifies which upgrade class is offered without constructing or owning an instance.

`FLimenUpgradeArray` serializes these records as a delta-updated collection. The shop creates an item for each selected class, adds it to the container, and marks it dirty so the fast-array replication system can send the change.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Upgrade` | `TSubclassOf<ULimenUpgrade>` | Empty/unassigned class | `UPROPERTY()` | Upgrade class represented by this offer entry. The shop assigns it from its configured catalog when generating offers. |

## Functions

### `FLimenUpgradeArrayItem`
```cpp
FLimenUpgradeArrayItem() = default;
```
* **Specifiers:** C++ default constructor.
* **Parameters:** None.
* **Returns:** A default-constructed item with no offer class assigned.
* **Behavior:** Performs no custom initialization; the shop assigns `Upgrade` before adding the entry to the replicated offer list.

## Lifecycle & Usage Notes

- Treat this as a replicated transport record managed by `ULimenUpgradeShopComponent`, not as a gameplay upgrade instance.
- The shop calls `MarkItemDirty()` after adding an item to `FLimenUpgradeArray::Items`; consumers receive the class reference as part of the fast-array update.

## Related
* [Upgrade Shop System](limen-upgrades-system-upgrade-shop.md)
* [Upgrade Shop Quick Start](limen-upgrades-quickstart-upgrade-shop.md)
* [Shop Component API](limen-upgrades-api-ulimen-upgrade-shop-component.md)
* [FLimenUpgradeArray API](limen-upgrades-api-flimen-upgrade-array.md)