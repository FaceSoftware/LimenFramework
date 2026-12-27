# FLimenLocomotionModule

 | |
 :--- | :--- |
 **Module** | `LimenLocomotion` |
 **Header** | `#include "LimenLocomotion.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ module interface implementation |

## Purpose & Role

`FLimenLocomotionModule` is the Unreal module implementation registered for the `LimenLocomotion` module. It provides the module startup and shutdown hooks required by `IModuleInterface`. The module has no subsystem registration or other work in either hook; its runtime functionality is provided by its components and Behavior Tree task.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override.
* **Behavior:** Empty implementation; loading the module performs no additional startup work.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override.
* **Behavior:** Empty implementation; unloading the module performs no additional cleanup work.

## Lifecycle & Usage Notes

Unreal's module manager creates and invokes this implementation through `IMPLEMENT_MODULE(FLimenLocomotionModule, LimenLocomotion)`. Game code does not instantiate it directly. The per-component runtime lifecycles are documented in the relevant system pages.

## Related
* [Module Overview](limen-locomotion-overview.md)