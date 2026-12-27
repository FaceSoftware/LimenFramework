# FLimenBackendModule

 | |
 :--- | :--- |
 **Module** | `LimenBackend` |
 **Header** | `#include "LimenBackend.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenBackendModule` is the Unreal module entry point registered for `LimenBackend`. Unreal's module manager invokes its startup and shutdown hooks as the module is loaded and unloaded. Backend setup and runtime object creation are not performed by these hooks; configured backend instances are managed by `ULimenBackendBridgeSubsystem`.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The current implementation has an empty body and performs no startup work.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The current implementation has an empty body and performs no explicit module-shutdown work.

## Lifecycle & Usage Notes

The module is registered with `IMPLEMENT_MODULE(FLimenBackendModule, LimenBackend)`. Consumers normally use the subsystem and backend interface rather than instantiate the module class themselves.

## Related
* [Backend Bridge](limen-backend-system-backend-bridge.md)
* [Quick Start](limen-backend-quickstart-backend-bridge.md)
* [`ULimenBackendBridgeSubsystem`](limen-backend-api-ulimen-backend-bridge-subsystem.md)