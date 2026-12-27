# ULimenItemSelectionWidget

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Widgets/LimenItemSelectionWidget.h"` |
 **Inherits** | `ULimenGameMenuWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenItemSelectionWidget` is a UMG base for presenting a list of `ALimenItemBase` classes and reporting a selected item actor. It owns the available class options and notifies a Blueprint event when that list changes. It does not create item actors or validate that a selected actor belongs to the available options.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnItemSelected` | `FItemSelectedDelegate` | Empty multicast delegate | `UPROPERTY(BlueprintAssignable)` | Dynamic event carrying the item actor supplied to `NotifyItemSelected`. |
 `Options` | `TArray<TSubclassOf<ALimenItemBase>>` | Empty | `UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess="true"))` | Current available item classes; assigned by `SetAvailableItemOptions`. |

## Functions

### `SetAvailableItemOptions`
```cpp
UFUNCTION(BlueprintCallable)
void SetAvailableItemOptions(const TArray<TSubclassOf<ALimenItemBase>>& InOptions);
```
* **Specifiers:** BlueprintCallable
* **Parameters:** `InOptions` — New available class list; empty or invalid entries are stored as given.
* **Returns:** Nothing.
* **Behavior:** Copies the array into `Options` and calls the Blueprint-implementable `AvailableItemsUpdated` event with the supplied array.

### `NotifyItemSelected`
```cpp
UFUNCTION(BlueprintCallable)
void NotifyItemSelected(ALimenItemBase* Item);
```
* **Specifiers:** BlueprintCallable
* **Parameters:** `Item` — Selected item actor; null is accepted.
* **Returns:** Nothing.
* **Behavior:** Broadcasts `OnItemSelected` with the supplied pointer without validating it against `Options`.

### `AvailableItemsUpdated`
```cpp
UFUNCTION(BlueprintImplementableEvent)
void AvailableItemsUpdated(const TArray<TSubclassOf<ALimenItemBase>>& ItemClasses);
```
* **Specifiers:** Protected BlueprintImplementableEvent
* **Parameters:** `ItemClasses` — Newly stored available classes.
* **Returns:** Nothing.
* **Behavior:** Called immediately by `SetAvailableItemOptions` for Blueprint UI refresh.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnItemSelected` | `FItemSelectedDelegate(ALimenItemBase* Item)` | When `NotifyItemSelected` is called. |

## Lifecycle & Usage Notes

Set options to drive the UI and call `NotifyItemSelected` from the widget's selection logic. The class list is not replicated and the component does not instantiate the class selected.

## Related
* [Items and Item Actions](limen-interaction-system-items.md)
* [Items Quick Start](limen-interaction-quickstart-items.md)
* [ALimenItemBase](limen-interaction-api-alimen-item-base.md)