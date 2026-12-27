# FLimenToolsModule

 | |
 :--- | :--- |
 **Module** | `LimenTools` |
 **Header** | `#include "LimenTools.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenToolsModule` is the Unreal module interface implementation registered for the `LimenTools` module. It provides the module startup and shutdown hooks. The current implementation performs no registration, initialization, or cleanup in either hook; runtime behavior is provided by the module's actors and attribute rather than by a module-owned subsystem.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** Override of `IModuleInterface::StartupModule()`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. Unreal calls the hook after loading the module; this module adds no startup work.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** Override of `IModuleInterface::ShutdownModule()`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. Unreal calls the hook during module shutdown, including before unloading for modules that support dynamic reloading; this module performs no cleanup.

## Lifecycle & Usage Notes

Unreal's module system owns the lifetime of `FLimenToolsModule`; application code does not need to instantiate it. `IMPLEMENT_MODULE(FLimenToolsModule, LimenTools)` registers this implementation for the `LimenTools` module. Since both hooks are empty, this class does not own actor or attribute lifecycle state.

## Related
* [Module Overview](limen-tools-overview.md)