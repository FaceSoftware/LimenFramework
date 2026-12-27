# FLimenFMODModule

 | |
 :--- | :--- |
 **Module** | `LimenFMOD` |
 **Header** | `#include "LimenFMOD.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenFMODModule` is the Unreal module interface implementation registered for the `LimenFMOD` module. Unreal's module manager invokes its lifecycle hooks when the module is loaded and unloaded. This class currently provides no service initialization or cleanup; the audio components and volume actors operate through their own object lifecycles.

Developers normally do not instantiate this type directly. The `IMPLEMENT_MODULE(FLimenFMODModule, LimenFMOD)` registration in the module implementation connects it to Unreal's module lifecycle.

## Properties

This type declares no properties.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Called by Unreal after loading the module. The current implementation is empty and performs no initialization.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Called by Unreal before unloading the module, including during shutdown and for dynamically reloadable modules. The current implementation is empty and performs no cleanup.

## Lifecycle & Usage Notes

- Unreal's module manager owns invocation of `StartupModule` and `ShutdownModule`; game code should not construct or call this module implementation directly.
- The module macro registers `FLimenFMODModule` under the name `LimenFMOD`.
- There are no properties, delegates, or events declared by this class.

## Related
* [Module Overview](limen-fmod-module-overview.md)