# FLimenItemHoldComponent_ReplicatedData

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/LimenHoldComponent.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

This structure is the replicated state payload for `ULimenHoldComponent`. It carries the currently held actor and the actor held immediately before it, allowing the component to broadcast old/new values when ownership changes or when a client receives a new current actor.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Current` | `TObjectPtr<AActor>` | Null-initialized | `UPROPERTY()` | Actor currently held, or null when not holding an actor. |
 `Previous` | `TObjectPtr<AActor>` | Null-initialized | `UPROPERTY()` | Actor previously held before the current value. |

## Functions

No constructors or methods are declared.

## Lifecycle & Usage Notes

The owning component replicates this structure with rep-notify. On clients, its callback broadcasts only when `Current` differs from the old value; `Previous` is retained as context but does not independently trigger an event.

## Related
* [Item Holding](limen-interaction-system-item-holding.md)
* [ULimenHoldComponent](limen-interaction-api-ulimen-hold-component.md)