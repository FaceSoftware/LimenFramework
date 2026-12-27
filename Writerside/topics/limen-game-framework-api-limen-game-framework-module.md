# FLimenGameFrameworkModule

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Header** | `#include "LimenGameFramework.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenGameFrameworkModule` is the Unreal module lifecycle implementation registered for the `LimenGameFramework` module. It provides the required startup and shutdown overrides. The current implementation does not perform module-specific initialization or resource cleanup; the gameplay framework behavior is implemented by the module's gameplay classes rather than these callbacks.

## Properties

This class declares no properties.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty implementation; it performs no startup work.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty implementation; it performs no shutdown work.

## Lifecycle & Usage Notes

Unreal's module manager invokes these callbacks when loading and unloading the module. `IMPLEMENT_MODULE(FLimenGameFrameworkModule, LimenGameFramework)` registers this class as the module implementation. The callbacks currently have no side effects.

## Related
* [Module Overview](limen-game-framework-overview.md)