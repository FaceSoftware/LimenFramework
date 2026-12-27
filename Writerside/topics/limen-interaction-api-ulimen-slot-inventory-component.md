# ULimenSlotInventoryComponent

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/LimenSlotInventoryComponent.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenSlotInventoryComponent` manages named slots whose definitions may restrict accepted actor classes. Items must implement `ILimenSlotInventoryItem` and report the requested slot as compatible. The component replicates slot names and their assigned interface item through a Fast Array and exposes separate delegates for slot creation, removal and item updates.

This component is not an `ILimenInventory` implementation: its legacy overrides are commented out and the class does not inherit that interface. Use its named-slot operations for equipment/loadout-style placement, rather than expecting the generic inventory API.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Slots` | `TSet<FLimenInventorySlot>` | Empty | `UPROPERTY(EditAnywhere, BlueprintReadOnly)` | Configured slot definitions, including optional class allowlists. These are converted to runtime replicated entries during initialization. |
 `OnSlotItemUpdated` | `FSlotUpdate` | Empty multicast delegate | Public member | Broadcast when the item assigned to a slot changes. |
 `OnSlotCreated` | `FSlotUpdate` | Empty multicast delegate | Public member | Broadcast when a runtime slot is created locally. |
 `OnSlotRemoved` | `FSlotUpdate` | Empty multicast delegate | Public member | Broadcast when a runtime slot is removed; the event carries its former item if present. |

## Functions

### `ULimenSlotInventoryComponent`
```cpp
ULimenSlotInventoryComponent();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** A replicated slot inventory component.
* **Behavior:** Requests component initialization and enables replication by default.

### `InitializeComponent` / `GetLifetimeReplicatedProps`
```cpp
virtual void InitializeComponent() override;
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** Overrides
* **Parameters:** `OutLifetimeProps` — Replication-property output for `GetLifetimeReplicatedProps`.
* **Returns:** Nothing.
* **Behavior:** Initialization calls `CreateSlots`, which associates the serializer with this component and on authority builds runtime entries from configured definitions. Replication registration includes the slot Fast Array with rep-notify/push-model parameters.

### `FindOrAddSlot` / `RemoveSlot`
```cpp
FLimenInventorySlot& FindOrAddSlot(const FName& SlotName);
void RemoveSlot(const FName& SlotName);
```
* **Specifiers:** C++ only
* **Parameters:** `SlotName` — Slot identifier.
* **Returns:** `FindOrAddSlot` returns the configured definition reference; removal returns nothing.
* **Behavior:** Both require that play has not begun (enforced with `check`). The first inserts and returns an unnamed definition if no matching name is configured; the second erases the configured definition. These methods edit the configuration set, not a begun-play runtime slot.

### `DynamicAddSlot` / `DynamicRemoveSlot`
```cpp
void DynamicAddSlot(const FName SlotName);
void DynamicRemoveSlot(const FName SlotName);
```
* **Specifiers:** C++ only
* **Parameters:** `SlotName` — Runtime slot name.
* **Returns:** Nothing.
* **Behavior:** Runtime add only proceeds after play begins on an authoritative owner, with a non-`None` name not already in the replicated array; it adds/marks an entry and emits slot-created notification. Runtime removal requires begun play and authority, removes a matching array entry, marks the array dirty and emits slot-removed notification. Removal does not require the name to be non-`None`.

### `DoesSlotExist`
```cpp
bool DoesSlotExist(const FName& SlotName) const;
```
* **Specifiers:** C++ only
* **Parameters:** `SlotName` — Slot name to test.
* **Returns:** Whether the local reconciled slot set contains that name.
* **Behavior:** Checks `ReplicatedSlotsSet`, not the configured `Slots` set directly.

### `AddItem`
```cpp
bool AddItem(const FName& SlotName, const TScriptInterface<ILimenSlotInventoryItem>& Item);
```
* **Specifiers:** C++ only
* **Parameters:** `SlotName` — Destination slot; `Item` — Slot-compatible item interface.
* **Returns:** True if assignment succeeded.
* **Behavior:** Requires begun play and authority, a valid item object, compatibility reported by `Item->CompatibleSlots()`, and that the item is not already assigned. If a configured definition has allowed classes, the actor must be `IsA` at least one. The runtime replicated slot must exist and be empty. Success sets the item, marks the array entry dirty and calls `SlotItemUpdated`.

### `GetItem`
```cpp
bool GetItem(const TScriptInterface<ILimenSlotInventoryItem>& Item);
```
* **Specifiers:** C++ only
* **Parameters:** `Item` — Exact interface instance to remove from its current slot.
* **Returns:** True if a matching runtime slot was found and cleared.
* **Behavior:** Requires begun play and authority, finds the slot by item equality, clears its item pointer, marks the entry dirty and broadcasts an empty item update for that slot.

### `GetItemFromSlot`
```cpp
TScriptInterface<ILimenSlotInventoryItem> GetItemFromSlot(const FName& SlotName);
template<typename T> T* GetItemFromSlot(const FName& SlotName);
template<typename T> TScriptInterface<T> GetItemInterfaceFromSlot(const FName& SlotName);
```
* **Specifiers:** C++ only; templates
* **Parameters:** `SlotName` — Slot to take from; `T` — UObject class or interface type for the typed variants.
* **Returns:** The removed slot item, cast pointer, or interface wrapper; null/empty if unavailable or incompatible.
* **Behavior:** The base overload requires begun play and authority, returns empty if the slot is absent/empty, otherwise clears and dirties the entry and broadcasts an empty slot update. The typed overloads consume through that same base function, then cast/wrap the result. The UObject template requires a UObject-derived type; the interface template requires an interface type.

### `PeekItemFromSlot`
```cpp
TScriptInterface<ILimenSlotInventoryItem> PeekItemFromSlot(FName SlotName) const;
template<typename T> T* PeekItemFromSlot(const FName& SlotName);
template<typename T> TScriptInterface<T> PeekItemInterfaceFromSlot(const FName& SlotName);
```
* **Specifiers:** C++ only; templates
* **Parameters:** `SlotName` — Slot to read; `T` — UObject class or interface type for typed variants.
* **Returns:** Current slot item or a cast/wrapped result; empty/null if absent or incompatible.
* **Behavior:** The non-template method reads the local reconciled slot set without removing the item or requiring authority. Typed overloads call it and cast/wrap the object. The header does not mark these templates const even though the underlying lookup is read-only.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnSlotItemUpdated` | `FSlotUpdate(const FName& SlotName, const TScriptInterface<ILimenSlotInventoryItem>& Item)` | When `SlotItemUpdated` changes the local slot's item, including successful add/remove and replicated changes. |
 `OnSlotCreated` | `FSlotUpdate(const FName& SlotName, const TScriptInterface<ILimenSlotInventoryItem>& Item)` | When local slot state is newly added; the component broadcasts an empty item for the new slot. |
 `OnSlotRemoved` | `FSlotUpdate(const FName& SlotName, const TScriptInterface<ILimenSlotInventoryItem>& Item)` | When a known local slot is removed; carries the item that was assigned immediately before removal. |

## Lifecycle & Usage Notes

Configured slots are materialized during initialization. Add/remove/query item methods that mutate contents are authority-only and require begun play; `PeekItemFromSlot` can be used against locally received state on clients. Runtime mutations update `ReplicatedSlotsSet` through component helpers or Fast Array callbacks. Changes to `AllowedClasses` do not retroactively evict an already assigned item.

## Related
* [Slot Inventory](limen-interaction-system-slot-inventory.md)
* [Slot Inventory Quick Start](limen-interaction-quickstart-slot-inventory.md)
* [FLimenInventorySlot](limen-interaction-api-flimen-inventory-slot.md)
* [FLimenReplicatedInventorySlotsArray](limen-interaction-api-flimen-replicated-inventory-slots-array.md)
* [ILimenSlotInventoryItem](limen-interaction-api-ilimen-slot-inventory-item.md)