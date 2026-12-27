# ILimenSlotInventoryItem

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Interfaces/LimenSlotInventoryItem.h"` |
 **Inherits** | None |
 **Reflection** | `UINTERFACE()` wrapper `ULimenSlotInventoryItem`; C++ interface `ILimenSlotInventoryItem` |

## Purpose & Role

`ILimenSlotInventoryItem` is the contract consumed by `ULimenSlotInventoryComponent` for slot compatibility and preferred placement. It is a standalone interface in the header; it does not inherit from `ILimenInventoryItem`. An item placed in a slot therefore needs to implement this interface, and implementations that also need to work with generic inventory must implement that other interface separately.

## Properties

No properties or member variables are declared.

## Functions

### `CompatibleSlots`
```cpp
virtual TArray<FName> CompatibleSlots() const = 0;
```
* **Specifiers:** Pure virtual C++ interface method
* **Parameters:** None.
* **Returns:** Slot names accepted by this item.
* **Behavior:** The slot inventory requires the target name to appear in this array before it accepts the item. The interface does not validate names or define a default.

### `DefaultSlot`
```cpp
virtual FName DefaultSlot() const = 0;
```
* **Specifiers:** Pure virtual C++ interface method
* **Parameters:** None.
* **Returns:** Preferred slot name for the item.
* **Behavior:** This interface only exposes the preference; `ULimenSlotInventoryComponent::AddItem` does not automatically use it, so calling code selects the destination explicitly.

## Lifecycle & Usage Notes

Implement the C++ interface and its reflected `UINTERFACE` wrapper on a UObject actor accepted by the slot component. The component stores the interface reference in a replicated slot entry; compatibility is checked on each server-side add.

## Related
* [Slot Inventory](limen-interaction-system-slot-inventory.md)
* [Slot Inventory Quick Start](limen-interaction-quickstart-slot-inventory.md)
* [ULimenSlotInventoryComponent](limen-interaction-api-ulimen-slot-inventory-component.md)
* [ILimenInventoryItem](limen-interaction-api-ilimen-inventory-item.md)