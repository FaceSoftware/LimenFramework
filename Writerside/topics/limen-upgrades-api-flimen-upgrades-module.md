# FLimenUpgradesModule

 | |
 :--- | :--- |
 **Module** | `LimenUpgrades` |
 **Header** | `#include "LimenUpgrades.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenUpgradesModule` is the Unreal module interface implementation registered for the `LimenUpgrades` module. It provides the module startup and shutdown hooks required by Unreal's module manager.

The current implementation performs no registration or teardown work in either hook. The upgrade components and objects are created and owned by game code; the module class does not expose a subsystem, factory, or shared service.

## Properties

This class declares no public or protected properties.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override from `IModuleInterface`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation body is empty; module loading does not register additional services or state here.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override from `IModuleInterface`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation body is empty; module unloading performs no explicit cleanup.

## Lifecycle & Usage Notes

- Unreal's module system constructs and invokes this implementation through `IMPLEMENT_MODULE(FLimenUpgradesModule, LimenUpgrades)` in the module source.
- Game code does not normally instantiate `FLimenUpgradesModule` directly. Its hooks currently have no behavior, and runtime upgrade functionality resides in the module's components and `ULimenUpgrade` objects.

## Related
* [Module Overview](limen-upgrades-overview.md)