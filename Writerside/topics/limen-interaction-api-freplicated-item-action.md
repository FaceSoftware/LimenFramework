# FReplicatedItemAction

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Items/LimenItemBase.h"` |
 **Inherits** | `FFastArraySerializerItem` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FReplicatedItemAction` is a Fast Array entry pairing an item action UObject with the `ALimenItemBase` that owns it. The item creates one entry for each configured action class on authority, then exposes the replicated objects through `GetItemActions()`.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ItemAction` | `TObjectPtr<ULimenItemAction>` | Null | `UPROPERTY()` | Replicated action UObject. |
 `Item` | `TObjectPtr<ALimenItemBase>` | Null | `UPROPERTY()` | Item paired with the action. |

## Functions

### `FReplicatedItemAction`
```cpp
FReplicatedItemAction() = default;
FReplicatedItemAction(ULimenItemAction* Action, ALimenItemBase* Item);
```
* **Specifiers:** C++ constructors
* **Parameters:** `Action`, `Item` — Action instance and owning item.
* **Returns:** Empty entry or entry containing both references.
* **Behavior:** The populated constructor stores the supplied pointers; it does not validate them or call `SetupAction`.

### Fast Array entry callbacks
```cpp
void PreReplicatedRemove(const FReplicatedItemActionList& InArraySerializer);
void PostReplicatedAdd(const FReplicatedItemActionList& InArraySerializer);
void PostReplicatedChange(const FReplicatedItemActionList& InArraySerializer);
```
* **Specifiers:** Fast Array callbacks
* **Parameters:** `InArraySerializer` — Parent action list.
* **Returns:** Nothing.
* **Behavior:** All three callbacks are empty; replication of the object references requires no additional entry-side reconciliation.

### `GetDebugString`
```cpp
FString GetDebugString();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A diagnostic string in the form `<item display name with spaces replaced>_Action_<action display name with spaces replaced>`, using `INVALID` for either missing object.
* **Behavior:** Reads display names from the paired item/action and substitutes spaces with underscores.

## Lifecycle & Usage Notes

The entry belongs to `FReplicatedItemActionList` inside the item actor. `ALimenItemBase::PostInitializeComponents` creates actions only on authority, binds their owning item, appends entries and marks the array dirty.

## Related
* [Items and Item Actions](limen-interaction-system-items.md)
* [ULimenItemAction](limen-interaction-api-ulimen-item-action.md)
* [FReplicatedItemActionList](limen-interaction-api-freplicated-item-action-list.md)