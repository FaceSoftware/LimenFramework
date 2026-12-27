# ILimenHoldableItem

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Interfaces/LimenHoldableItem.h"` |
 **Inherits** | None |
 **Reflection** | `UINTERFACE()` wrapper `ULimenHoldableItem`; C++ marker interface `ILimenHoldableItem` |

## Purpose & Role

`ILimenHoldableItem` is an empty marker interface for actors that a game considers eligible to be held. It provides a reflected type check but no methods, properties or default behavior. `ULimenHoldComponent` does not currently enforce this marker; callers can use it as their own eligibility policy.

## Properties

No properties or member variables are declared.

## Functions

No interface functions are declared.

## Lifecycle & Usage Notes

Implement `ILimenHoldableItem` on an actor class to make it discoverable through Unreal's interface checks. The hold component itself accepts any non-null actor and does not call an interface method.

## Related
* [Item Holding](limen-interaction-system-item-holding.md)
* [Item Holding Quick Start](limen-interaction-quickstart-item-holding.md)
* [ULimenHoldComponent](limen-interaction-api-ulimen-hold-component.md)