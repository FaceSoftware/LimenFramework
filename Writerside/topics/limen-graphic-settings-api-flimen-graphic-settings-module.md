# FLimenGraphicSettingsModule

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "LimenGraphicSettings.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenGraphicSettingsModule` is the Unreal module entry point registered under the `LimenGraphicSettings` module name. Its startup and shutdown hooks are present to satisfy the module interface, but the implementation currently performs no registration, allocation, or cleanup in either hook. Runtime subsystem and setting setup is handled by the subsystem and setting classes, not by this module object.

The class is declared in the module's public header but has no `LIMENGRAPHICSETTINGS_API` export annotation.

## Properties

This class declares no public or protected data properties.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty implementation. Unreal calls it after the module is loaded.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty implementation. Unreal calls it immediately before the module is unloaded.

## Lifecycle & Usage Notes

The module manager owns the lifecycle of the module interface instance. There is no module-specific setup or teardown to call directly, and consumers should acquire the runtime subsystem rather than instantiate this class.

## Related
* [Module Overview](limen-graphic-settings-overview.md)
* [Graphic Settings Subsystem API Reference](limen-graphic-settings-api-ulimen-graphical-settings-subsystem.md)