# ULimenToggle

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Interfaces/LimenToggle.h"` |
| **Inherits** | `UInterface` |
| **Reflection** | `UINTERFACE(BlueprintType, Blueprintable)` |

## Purpose & Role

`ULimenToggle` is the reflection wrapper for [`ILimenToggle`](limen-core-api-ilimen-toggle.md), enabling Blueprint-visible types to implement the toggle interface. It contains no toggle behavior itself.

## Properties

No properties.

## Functions

No public or protected functions are declared by this reflection wrapper.

## Lifecycle & Usage Notes

Implement `ILimenToggle` on an interactive object that needs explicit turn-on and turn-off events.

## Related
* [Actor Interfaces](limen-core-system-actor-interfaces.md)
* [Quick Start](limen-core-quickstart-actor-interfaces.md)
* [`ILimenToggle`](limen-core-api-ilimen-toggle.md)