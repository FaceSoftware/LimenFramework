# ULimenInventoryWidget

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Widgets/LimenInventoryWidget.h"` |
 **Inherits** | `ULimenGameMenuWidget` |
 **Reflection** | `UCLASS(Abstract, Blueprintable)` |

## Purpose & Role

`ULimenInventoryWidget` is an abstract UMG menu base that binds to a `ULimenInventoryComponent` and exposes an inventory-bound Blueprint event. It also declares an action-selection request delegate for item UI integrations, but this class's current implementation does not broadcast that delegate or create an item-action menu.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnItemActionRequested` | `FItemActionUIRequest` | Empty multicast delegate | `UPROPERTY(BlueprintAssignable, BlueprintCallable)` | Dynamic delegate carrying an item action request. No method in this class currently broadcasts it. |
 `BoundInventory` | `TObjectPtr<ULimenInventoryComponent>` | Null | `UPROPERTY()` | Inventory component currently bound to this menu. |

## Functions

### `NativeConstruct`
```cpp
virtual void NativeConstruct() override;
```
* **Specifiers:** Override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the base widget's `NativeConstruct`; it does not bind to an inventory automatically.

### `BindInventory`
```cpp
UFUNCTION(BlueprintCallable)
void BindInventory(ULimenInventoryComponent* NewBoundInventory);
```
* **Specifiers:** BlueprintCallable
* **Parameters:** `NewBoundInventory` — Inventory to associate with this widget; null is accepted.
* **Returns:** Nothing.
* **Behavior:** Stores the component pointer and immediately calls the Blueprint-implementable `InventoryBound` event with the stored value.

### `GetBoundInventory`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Inventory Widget")
ULimenInventoryComponent* GetBoundInventory() const;
```
* **Specifiers:** BlueprintCallable
* **Parameters:** None.
* **Returns:** Bound inventory or null.
* **Behavior:** Returns the stored object pointer without extra validation.

### `InventoryBound`
```cpp
UFUNCTION(BlueprintImplementableEvent)
void InventoryBound(ULimenInventoryComponent* Inventory);
```
* **Specifiers:** BlueprintImplementableEvent; protected
* **Parameters:** `Inventory` — The component just stored, possibly null.
* **Returns:** Nothing.
* **Behavior:** Called synchronously by `BindInventory`; implement UI refresh/binding logic in Blueprint.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnItemActionRequested` | `FItemActionUIRequest(ULimenItemAction* ActionRequest)` | Declared for consumers to broadcast; this widget implementation does not broadcast it. |

## Lifecycle & Usage Notes

Call `BindInventory` after constructing the widget and again if the represented inventory changes. `BoundInventory` is a reflected object reference. The base widget does not subscribe to inventory delegates or automatically display contents.

## Related
* [Inventory](limen-interaction-system-inventory.md)
* [Inventory Quick Start](limen-interaction-quickstart-inventory.md)
* [ULimenInventoryComponent](limen-interaction-api-ulimen-inventory-component.md)