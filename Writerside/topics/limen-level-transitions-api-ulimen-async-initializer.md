# ULimenAsyncInitializer

 | |
 :--- | :--- |
 **Module** | `LimenLevelTransitions` |
 **Header** | `#include "Interface/LimenAsyncInitializer.h"` |
 **Inherits** | `UInterface` |
 **Reflection** | `UINTERFACE()` |

## Purpose & Role

`ULimenAsyncInitializer` is the reflected Unreal interface type paired with the native `ILimenAsyncInitializer` contract. Actors and actor components advertise this interface so the loading-screen liaisons can find them through Unreal's interface checks while a map is starting.

This reflected wrapper declares no functions or properties of its own. The work-state query is declared on [`ILimenAsyncInitializer`](limen-level-transitions-api-ilimen-async-initializer.md). During a transition, both supplied liaisons scan actors in the current world, skip invalid or destroying actors, and check registered components; any implementer returning `true` keeps the PSO/initializer phase pending.

## Lifecycle & Usage Notes

This type exists for Unreal reflection/interface identity and is not instantiated as a subsystem or runtime service. Implement the native interface alongside the reflected interface on an actor or actor component. The transition backends invoke the generated `Execute_IsWorking` dispatch path on objects reporting `Implements<ULimenAsyncInitializer>()`.

## Related
* [Async Initialization System](limen-level-transitions-system-async-initialization.md)
* [Async Initialization Quick Start](limen-level-transitions-quickstart-async-initialization.md)
* [Native Async Initializer API](limen-level-transitions-api-ilimen-async-initializer.md)