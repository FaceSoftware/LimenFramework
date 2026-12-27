# FLimenWeaponsModule

 | |
 :--- | :--- |
 **Module** | `LimenWeapons` |
 **Header** | `#include "LimenWeapons.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenWeaponsModule` is the Unreal module interface implementation registered for the LimenWeapons runtime module. Unreal's module manager invokes its lifecycle hooks when the module loads and unloads. The current implementation does not register services, bind delegates, or release custom resources.

## Properties

This class declares no properties.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Empty implementation; performs no module-specific startup work.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Empty implementation; performs no module-specific shutdown work.

## Lifecycle & Usage Notes

The module is registered through `IMPLEMENT_MODULE(FLimenWeaponsModule, LimenWeapons)`. Consumers normally use the module's public types rather than instantiate this class directly.

## Related
* [Module Overview](limen-weapons-overview.md)