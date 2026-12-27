# FLimenModularSettingsModule

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "LimenModularSettings.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ module class |

## Purpose & Role

`FLimenModularSettingsModule` is the Unreal module interface instance registered for the `LimenModularSettings` module. It provides the conventional startup and shutdown entry points. Both implementations are empty, so this module performs no manual registration or cleanup in these callbacks.

## Properties

No properties are declared.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** `IModuleInterface` override
* **Behavior:** Empty; no module startup work is performed.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** `IModuleInterface` override
* **Behavior:** Empty; no module-specific teardown is performed.

## Lifecycle & Usage Notes

Unreal's `IMPLEMENT_MODULE(FLimenModularSettingsModule, LimenModularSettings)` associates this class with the module. Settings subsystem and widget lifecycles are owned by their respective classes, not these module callbacks.

## Related
* [Module Overview](limen-modular-settings-overview.md)