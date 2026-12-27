# FLimenGlobalRandomStreamModule

 | |
 :--- | :--- |
 **Module** | `LimenGlobalRandomStream` |
 **Header** | `#include "LimenGlobalRandomStream.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenGlobalRandomStreamModule` is the Unreal module-manager entry point for the `LimenGlobalRandomStream` runtime module. It provides the module lifecycle callbacks required by `IModuleInterface`; it does not own the random stream, configure settings, or perform feature initialization. The stream itself is owned by [`ULimenGlobalRandomStreamSubsystem`](limen-global-random-stream-api-ulimen-global-random-stream-subsystem.md).

The module implementation registers this class through `IMPLEMENT_MODULE`. Developers normally do not instantiate or call it directly; Unreal loads the module and invokes its lifecycle methods.

## Properties

This class declares no public or protected properties.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override of `IModuleInterface::StartupModule`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. The module does not register additional systems or perform explicit startup work here.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override of `IModuleInterface::ShutdownModule`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. No explicit teardown is performed by this module callback.

## Lifecycle & Usage Notes

Unreal's module manager invokes `StartupModule` when loading the module and `ShutdownModule` when unloading it. Both callbacks currently have empty implementations, so there is no module-owned state to initialize or release. The subsystem's own lifecycle is separate and is described in its [API reference](limen-global-random-stream-api-ulimen-global-random-stream-subsystem.md).

## Related
* [Random Stream System](limen-global-random-stream-system-random-stream.md)
* [Module Overview](limen-global-random-stream-overview.md)