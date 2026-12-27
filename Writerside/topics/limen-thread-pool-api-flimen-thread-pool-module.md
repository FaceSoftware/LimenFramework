# FLimenThreadPoolModule

| |
:--- | :--- |
**Module** | `LimenThreadPool` |
**Header** | `#include "LimenThreadPool.h"` |
**Inherits** | `IModuleInterface` |
**Reflection** | Plain C++ |

## Purpose & Role

`FLimenThreadPoolModule` is the Unreal module interface implementation registered for the `LimenThreadPool` module. Unreal invokes its startup and shutdown hooks as the module is loaded and unloaded. The class is an engine integration point, not the thread-pool API used to submit work; obtain the game-instance subsystem for that purpose.

The class is not declared with the module export macro, and its methods currently perform no setup or cleanup. Worker ownership and lifecycle belong to [`ULimenThreadPoolSubsystem`](limen-thread-pool-api-ulimen-thread-pool-subsystem.md), not to this module object.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. It does not create workers or initialize other services.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. It does not stop workers; subsystem teardown is responsible for that lifecycle.

## Lifecycle & Usage Notes

The module is registered by `IMPLEMENT_MODULE(FLimenThreadPoolModule, LimenThreadPool)` in the private implementation. Developers normally do not construct or call this class directly.

## Related
* [Thread-Pool Subsystem API](limen-thread-pool-api-ulimen-thread-pool-subsystem.md)
* [Module Overview](limen-thread-pool-overview.md)