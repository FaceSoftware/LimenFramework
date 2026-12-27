# ILimenAnimatedActor

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Interfaces/LimenAnimatedActor.h"` |
| **Inherits** | Plain Unreal interface type |
| **Reflection** | C++ interface paired with `ULimenAnimatedActor` |

## Purpose & Role

`ILimenAnimatedActor` defines a single Blueprint-implementable action for actors/objects that can start their animation on demand. Callers can invoke the interface without depending on a concrete animation class; the interface itself owns no animation state or default playback logic.

## Properties

No properties.

## Functions

### `PlayAnimation`
```cpp
UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
void PlayAnimation();
```
* **Specifiers:** `BlueprintCallable`, `BlueprintImplementableEvent`.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Implemented by the Blueprint or C++ class that adopts the interface; no native default implementation is supplied.

## Lifecycle & Usage Notes

The paired reflection wrapper is [`ULimenAnimatedActor`](limen-core-api-ulimen-animated-actor.md). Implementers decide which animation plays and how repeated calls behave.

## Related
* [Actor Interfaces](limen-core-system-actor-interfaces.md)
* [Quick Start](limen-core-quickstart-actor-interfaces.md)
* [`ULimenAnimatedActor`](limen-core-api-ulimen-animated-actor.md)