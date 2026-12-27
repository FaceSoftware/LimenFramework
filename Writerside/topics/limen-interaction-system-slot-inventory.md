# Slot Inventory

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Entry Point** | `ULimenSlotInventoryComponent` |
 **Dependencies** | `Core`, `LimenCore` (public); `CoreUObject`, `Engine`, `NetCore` (private) |

## Overview & Problem Solved

A slot inventory holds at most one item in each **named** slot, such as `Head` or `LeftHand`. Items declare which slot names accept them, and slots can further restrict item classes. Use it for equipment and quick slots; use [Inventory](limen-interaction-system-inventory.md) for a bag of items.

The component does not implement `ILimenInventory`, and it never calls `PickUp`, attaches, hides or destroys an item.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenSlotInventoryComponent`](limen-interaction-api-ulimen-slot-inventory-component.md) | Authority-driven slot container. |
 [`FLimenInventorySlot`](limen-interaction-api-flimen-inventory-slot.md) | Slot definition: `SlotName` and `AllowedClasses`. Definitions are compared and hashed by name. |
 [`ILimenSlotInventoryItem`](limen-interaction-api-ilimen-slot-inventory-item.md) | Implemented by items: `CompatibleSlots()` and `DefaultSlot()`. |
 [`FLimenReplicatedInventorySlotsArray`](limen-interaction-api-flimen-replicated-inventory-slots-array.md) | Fast array of runtime slots; its callbacks mirror changes on clients. |
 [`FLimenReplicatedInventorySlot`](limen-interaction-api-flimen-replicated-inventory-slot.md) | One runtime slot: name and item reference. |

The component exposes no `UFUNCTION`s; all operations are C++.

It keeps three collections:

* `Slots` – the configured definitions (protected, `EditAnywhere, BlueprintReadOnly`).
* `ReplicatedSlots` – the runtime slots, written by the authority.
* `ReplicatedSlotsSet` – a private local mirror used by `DoesSlotExist` and the `Peek*` methods and to suppress duplicate notifications.

### Delegates

All are native multicast delegates with the signature `(const FName& SlotName, const TScriptInterface<ILimenSlotInventoryItem>& Item)`.

Delegate | When it fires | `Item` |
:--- | :--- | :--- |
`OnSlotCreated` | A runtime slot first appears. | Null |
`OnSlotItemUpdated` | A slot's item changes. | New item, or null when emptied |
`OnSlotRemoved` | A runtime slot is removed. | The item it held, possibly null |

## Lifecycle & Data Flow

### Initialization

1. Slots are configured in the `Slots` set (editor) or with `FindOrAddSlot` (C++, for example in the owning actor's constructor).
2. `InitializeComponent` runs `CreateSlots`, which links the fast array to the component.
3. On the authority it builds one runtime slot per definition and broadcasts `OnSlotCreated` for each. This happens before `BeginPlay`.
4. Clients do not build slots from their definitions; slots arrive through replication.

### Runtime Execution

#### Configuration and runtime slot changes

Method | When allowed | Effect |
:--- | :--- | :--- |
`FindOrAddSlot(Name)` | Before `BeginPlay` (`check`) | Returns the definition, adding it if needed. |
`RemoveSlot(Name)` | Before `BeginPlay` (`check`) | Removes the definition. |
`DynamicAddSlot(Name)` | After `BeginPlay`, authority | Adds a runtime slot; ignores `None` and duplicates. |
`DynamicRemoveSlot(Name)` | After `BeginPlay`, authority | Removes the runtime slot and drops its item reference. Fires `OnSlotRemoved`, not `OnSlotItemUpdated`. |

`FindOrAddSlot` and `RemoveSlot` change definitions only. Runtime slots are built once, so after component initialization a new definition gets no slot and a removed definition keeps its slot. Do not change `SlotName` through the reference returned by `FindOrAddSlot`, because the set hashes by name.

#### Equipping

`AddItem(SlotName, Item)` returns `true` only when all of these hold:

1. the component has begun play and the owner has authority;
2. the item is valid and `CompatibleSlots()` contains the name;
3. the item is not already in any slot;
4. if a definition with this name has `AllowedClasses`, the item is an instance of one of them (subclasses included). A list containing only null entries rejects every item;
5. the runtime slot exists and is empty.

On success it stores the item, marks the entry dirty and fires `OnSlotItemUpdated`. It never replaces or swaps an item.

#### Removing and querying

Method | Authority and begun play required | Result |
:--- | :--- | :--- |
`GetItem(Item)` | Yes | Empties the slot holding the item; returns `bool`. |
`GetItemFromSlot(Name)` | Yes | Empties the slot and returns its item. |
`GetItemFromSlot<T>(Name)` | Yes | Same, cast to a `UObject` type. |
`GetItemInterfaceFromSlot<T>(Name)` | Yes | Same, wrapped as `TScriptInterface<T>` for any native interface, including ones unrelated to `ILimenSlotInventoryItem`. |
`PeekItemFromSlot(Name)` | No | Returns the item. |
`PeekItemFromSlot<T>(Name)` | No | Returns it cast to a `UObject` type. |
`PeekItemInterfaceFromSlot<T>(Name)` | No | Returns it as another interface. |
`DoesSlotExist(Name)` | No | Tests the local slot set. |

Each successful removal fires `OnSlotItemUpdated` with a null item. The typed extraction helpers remove the item **even when the cast fails** or the object does not implement `T`, so the reference is lost. Peek first. The templated peeks are not `const` member functions.

#### Replication

The fast array is a push-model property that replicates slot names and item references to all connections. On clients:

* added entries create the local slot (`OnSlotCreated`) and then apply its item (`OnSlotItemUpdated`);
* changed entries apply the new item;
* removed entries remove the local slot (`OnSlotRemoved`);
* `PostReplicatedReceive` re-synchronizes all entries, and unchanged values are ignored.

Each delegate therefore fires once per real change, and `DoesSlotExist` and the `Peek*` methods work on clients.

### Teardown

The component does not override `EndPlay` or `UninitializeComponent`. Destroying it or its owner leaves equipped actors alive and fires no delegates. Unequip, detach or destroy them yourself.

## Decoupling & Extension Points

* Implement `ILimenSlotInventoryItem` on any item actor, usually alongside `ALimenItemBase`.
* Bind `OnSlotItemUpdated` to attach, detach, show or hide equipment on every machine. The emptied notification carries no item, so remember what you attached per slot.
* Also bind `OnSlotRemoved` if you remove slots at runtime.
* Read `DefaultSlot()` in your equip code. The component itself never uses it.

## Limitations & Edge Cases

* **Destroying an equipped item** does not empty its slot. In addition, the local mirror used by `Peek*` is not a `UPROPERTY`, so garbage collection neither sees nor clears its item references; a peek after the actor has been purged can return a dangling pointer. Empty the slot before destroying the item.
  <!-- BUG: ULimenSlotInventoryComponent::ReplicatedSlotsSet is not a UPROPERTY, so its item references can dangle after an equipped item is destroyed. -->
* Delegates bound in `BeginPlay` miss `OnSlotCreated` for configured slots on the authority.
* Dynamically added slots have no class restriction unless a definition with the same name exists on the server. Re-adding a removed configured slot therefore restores its restriction.
* `CompatibleSlots()` and `AllowedClasses` are checked only at `AddItem`.
* The component does not check whether the item is held by another inventory.
* There are no RPCs. A client must ask the server through your own code.
* Item actors must replicate for clients to resolve them.
* The `ILimenSlotInventoryItem` UInterface wrapper is declared without `LIMENINTERACTION_API`.
  <!-- TODO: verify that implementing and casting to ILimenSlotInventoryItem links from other modules. -->

## Related

* [Quick Start: Slot Inventory](limen-interaction-quickstart-slot-inventory.md)
* [Items and Item Actions](limen-interaction-system-items.md)
* [Module Overview](limen-interaction-module-overview.md)
