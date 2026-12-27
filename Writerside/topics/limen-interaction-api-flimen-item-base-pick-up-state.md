# FLimenItemBase_PickUpState

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Items/LimenItemBase.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FLimenItemBase_PickUpState` stores the controller and pawn context together with the dropped-state flag for an `ALimenItemBase`. It is replicated as one property with rep-notify, allowing the item to replay its pickup or drop behavior and events on clients when the state changes.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `InController` | `TObjectPtr<AController>` | Null-initialized | `UPROPERTY()` | Controller associated with the pickup/drop state. |
 `InPawn` | `TObjectPtr<APawn>` | Null-initialized | `UPROPERTY()` | Pawn associated with the pickup/drop state. |
 `bIsDropped` | `bool` | `false` | `UPROPERTY()` | Whether the item is marked dropped; pickup sets false and drop sets true. |

## Functions

No constructors or methods are declared.

## Lifecycle & Usage Notes

`ALimenItemBase::PickUp` and `Drop` update this structure only on authority and mark it dirty. Its private rep-notify calls the item's `PickedUp` or `Dropped` hook and broadcasts the matching event on the receiving instance.

## Related
* [Items and Item Actions](limen-interaction-system-items.md)
* [ALimenItemBase](limen-interaction-api-alimen-item-base.md)