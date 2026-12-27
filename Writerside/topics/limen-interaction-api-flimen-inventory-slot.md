# FLimenInventorySlot

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/LimenSlotInventoryComponent.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FLimenInventorySlot` is an editable slot definition used by `ULimenSlotInventoryComponent`. It gives a slot a stable `FName` and optionally restricts the actor classes accepted there. Runtime slot contents are stored separately in `FLimenReplicatedInventorySlot` entries.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `SlotName` | `FName` | `NAME_None` | `UPROPERTY(EditAnywhere, BlueprintReadOnly)` | Slot identifier used by component operations and equality/hash comparisons. |
 `AllowedClasses` | `TArray<TObjectPtr<UClass>>` | Empty | `UPROPERTY(EditAnywhere, BlueprintReadOnly)` | Optional actor classes permitted in this slot. When non-empty, additions must be `IsA` one of these classes. |

## Functions

### `FLimenInventorySlot`
```cpp
FLimenInventorySlot() = default;
explicit FLimenInventorySlot(const FName& InSlotName);
```
* **Specifiers:** C++ constructors
* **Parameters:** `InSlotName` — Slot identifier for the named constructor.
* **Returns:** An unnamed slot or a slot initialized with the supplied name.
* **Behavior:** The named constructor assigns only `SlotName`; allowed classes remain empty.

### Equality operators
```cpp
bool operator==(const FLimenInventorySlot& Other) const;
bool operator==(const FName& InSlotName) const;
```
* **Specifiers:** C++ operators
* **Parameters:** `Other` or `InSlotName` — Value to compare with this slot.
* **Returns:** True when the compared slot/name has the same `SlotName`.
* **Behavior:** Slot identity is based on name only; `AllowedClasses` do not participate. `GetTypeHash` likewise hashes `SlotName`.

## Lifecycle & Usage Notes

Configured slots are copied into replicated runtime entries when the component initializes. Component methods `FindOrAddSlot` and `RemoveSlot` are restricted to before play; use dynamic slot methods for authority-side runtime changes.

## Related
* [Slot Inventory](limen-interaction-system-slot-inventory.md)
* [ULimenSlotInventoryComponent](limen-interaction-api-ulimen-slot-inventory-component.md)