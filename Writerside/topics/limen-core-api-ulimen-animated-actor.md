# ULimenAnimatedActor

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Interfaces/LimenAnimatedActor.h"` |
| **Inherits** | `UInterface` |
| **Reflection** | `UINTERFACE()` |

## Purpose & Role

`ULimenAnimatedActor` is the Unreal reflection wrapper for the [`ILimenAnimatedActor`](limen-core-api-ilimen-animated-actor.md) interface. It allows Unreal to recognize objects that implement the animation interface; behavior is declared on the `I` interface, not this wrapper.

## Properties

No properties.

## Functions

No public or protected functions are declared by this reflection wrapper.

## Lifecycle & Usage Notes

Implement the paired `ILimenAnimatedActor` interface on an actor or UObject that needs to expose `PlayAnimation` to Blueprint callers.

## Related
* [Actor Interfaces](limen-core-system-actor-interfaces.md)
* [Quick Start](limen-core-quickstart-actor-interfaces.md)
* [`ILimenAnimatedActor`](limen-core-api-ilimen-animated-actor.md)