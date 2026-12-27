# FLimenTriggersModule

 | |
 :--- | :--- |
 **Module** | `LimenTriggers` |
 **Header** | `#include "LimenTriggers.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenTriggersModule` is LimenTriggers' Unreal module interface implementation. Unreal's module system invokes its startup and shutdown hooks as the module is loaded and unloaded. The implementation currently performs no registration, initialization, or cleanup in either hook; trigger actors own their runtime collision behavior independently.

Application and gameplay code normally does not need to instantiate or query this class. It exists as the module entry-point type passed to `IMPLEMENT_MODULE` for `LimenTriggers`.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** The implementation is empty. It does not register module services or perform other startup work.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** The implementation is empty. It does not release services or perform other shutdown work.

## Lifecycle & Usage Notes

Unreal's module framework owns the module lifecycle and calls the overrides; the class is registered with `IMPLEMENT_MODULE(FLimenTriggersModule, LimenTriggers)`. There are no class-declared properties, delegates, or per-instance gameplay state. The public header's comments describe service registration and release, but the current `.cpp` implementations contain no such operations.

## Related
* [LimenTriggers Module Overview](limen-triggers-overview.md)