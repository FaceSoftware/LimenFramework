# ILimenAsyncInitializer

 | |
 :--- | :--- |
 **Module** | `LimenLevelTransitions` |
 **Header** | `#include "Interface/LimenAsyncInitializer.h"` |
 **Inherits** | None (native interface paired with `ULimenAsyncInitializer`) |
 **Reflection** | `UINTERFACE()` pair; native C++ interface |

## Purpose & Role

`ILimenAsyncInitializer` is the native contract for an actor or actor component that performs startup work asynchronously. A loading-screen liaison calls its `IsWorking` query while the destination world starts. Returning `true` keeps the liaison's work-completion phase pending; returning `false` allows the backend to proceed once its other gates, such as PSO compilation, are also clear.

The contract separates startup work from the loading-screen backend: implementers own their own initialization and completion state, while the liaison only queries it. The reflected partner is [`ULimenAsyncInitializer`](limen-level-transitions-api-ulimen-async-initializer.md).

## Properties

This interface declares no properties.

## Functions

### `IsWorking`
```cpp
bool IsWorking() const;
```
* **Specifiers:** `UFUNCTION(BlueprintNativeEvent, Category="Limen|Level Transitions")`
* **Parameters:** None.
* **Returns:** `true` while the implementer's asynchronous startup work is still in progress; `false` when that work is complete.
* **Behavior:** Reflected event query dispatched by `ILimenAsyncInitializer::Execute_IsWorking`. The liaison tests it for actors implementing the interface and for registered components implementing it.

### `IsWorking_Implementation`
```cpp
virtual bool IsWorking_Implementation() const = 0;
```
* **Specifiers:** C++ only; pure virtual implementation hook
* **Parameters:** None.
* **Returns:** The implementer's current work-in-progress state.
* **Behavior:** Native classes must supply the implementation. Blueprint-native implementations may provide the reflected event behavior; this header does not include a default implementation.

## Lifecycle & Usage Notes

Implement the interface on an actor or component that is relevant to destination-world startup, and make its return value reflect the actual lifetime of that startup work. The liaison scans actors from the current `UWorld`, skips invalid actors and actors being destroyed, then checks each actor's components and includes only valid, registered components. Unregistered components are not queried. Polling occurs as part of the backend's transition work loop, so the query should be safe to call repeatedly and should not rely on being called only once.

The check is performed from the MoviePlayer liaison's Slate pre-tick transition processing or from the Lyra-like liaison's game tick. Implementations should therefore keep this query suitable for those runtime/game-thread call sites and avoid blocking on unfinished work.

## Related
* [Async Initialization System](limen-level-transitions-system-async-initialization.md)
* [Async Initialization Quick Start](limen-level-transitions-quickstart-async-initialization.md)
* [Reflected Async Initializer API](limen-level-transitions-api-ulimen-async-initializer.md)
* [MoviePlayer Liaison API](limen-level-transitions-api-ulimen-movie-player-loading-screen-liaison.md)
* [Lyra-like Liaison API](limen-level-transitions-api-ulimen-lyra-like-loading-screen-liaison.md)