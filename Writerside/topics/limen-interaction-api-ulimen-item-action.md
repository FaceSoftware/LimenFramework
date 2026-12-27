# ULimenItemAction

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "ItemActions/LimenItemAction.h"` |
 **Inherits** | `ULimenReplicatedUObject` |
 **Reflection** | `UCLASS(Abstract, BlueprintType, Blueprintable)` |

## Purpose & Role

`ULimenItemAction` is an instanced, replicated UObject representing an operation associated with an `ALimenItemBase`. Item classes select action subclasses through their configured action-class list; the item constructs and binds those objects on authority during component initialization. Subclasses override activation/deactivation and availability behavior to implement concrete actions.

The base class supplies display metadata and a bound-item accessor. It does not activate itself, broadcast an action event, or define action availability beyond the default `true` result.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ActionDisplayName` | `FText` | `"DefaultActionDisplayName"` | `UPROPERTY(EditDefaultsOnly, Category="Item Action")` | User-facing action name. |
 `ActionDescription` | `FText` | `"DefaultActionDescription"` | `UPROPERTY(EditDefaultsOnly, Category="Item Action")` | User-facing action description. |

## Functions

### `ULimenItemAction`
```cpp
ULimenItemAction();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** A new, initially unbound action object.
* **Behavior:** Sets the display name and description to their default placeholder text.

### `SetupAction`
```cpp
virtual void SetupAction(ALimenItemBase* InItem);
```
* **Specifiers:** C++ virtual
* **Parameters:** `InItem` — Required owning item; checked non-null.
* **Returns:** Nothing.
* **Behavior:** Stores a weak reference to the item. Item setup calls this after creating the action with the item as its UObject outer.

### `ActivateAction` / `DeactivateAction`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Items")
virtual void ActivateAction(AController* InController, APawn* InPawn);
UFUNCTION(BlueprintCallable, Category="Limen|Items")
virtual void DeactivateAction(AController* InController, APawn* InPawn);
```
* **Specifiers:** BlueprintCallable; virtual
* **Parameters:** `InController`, `InPawn` — Context supplied by the caller; may be null.
* **Returns:** Nothing.
* **Behavior:** Empty base hooks. Subclasses implement the actual effect and cleanup; this base does not enforce authority or availability.

### `CanPerformAction`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
virtual bool CanPerformAction() const;
```
* **Specifiers:** BlueprintCallable; virtual
* **Parameters:** None.
* **Returns:** `true` in the base implementation.
* **Behavior:** Subclasses can override the default availability rule.

### `GetDisplayName` / `GetDescription`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
const FText& GetDisplayName() const;
UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
const FText& GetDescription() const;
```
* **Specifiers:** BlueprintCallable
* **Parameters:** None.
* **Returns:** Const references to the configured metadata fields.
* **Behavior:** Read-only accessors; no localization or fallback is applied.

### `GetBoundItem`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
ALimenItemBase* GetBoundItem() const;
template<typename T> T* GetBoundItem();
template<typename T> T* GetBoundItemChecked();
```
* **Specifiers:** Base accessor is BlueprintCallable; templates are C++ only.
* **Parameters:** `T` — Requested UObject-derived item type.
* **Returns:** Bound item, typed cast or checked cast result.
* **Behavior:** The base method returns the stored weak item when valid, otherwise falls back to the typed outer (actions are constructed with the item as their outer). The typed helper uses `Cast`, returning null on mismatch; `GetBoundItemChecked` uses `CastChecked` and asserts on failure.

## Lifecycle & Usage Notes

The action is created with the item as its outer and a weak item pointer is set by `SetupAction` on authority. This fallback outer lookup allows access when the explicit weak binding is not available on a replica. The action class is abstract, so use a concrete Blueprint/C++ subclass in an item's action list.

## Related
* [Items and Item Actions](limen-interaction-system-items.md)
* [Items Quick Start](limen-interaction-quickstart-items.md)
* [ALimenItemBase](limen-interaction-api-alimen-item-base.md)
* [FReplicatedItemAction](limen-interaction-api-freplicated-item-action.md)