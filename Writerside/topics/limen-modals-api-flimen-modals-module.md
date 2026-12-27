# FLimenModalsModule

 | |
 :--- | :--- |
 **Module** | `LimenModals` |
 **Header** | `#include "LimenModals.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenModalsModule` is the Unreal module interface implementation registered for the `LimenModals` module. The module manager invokes its startup and shutdown hooks as the module is loaded and unloaded.

The current implementation performs no setup or teardown work in either hook. Modal configuration and widget creation belong to the developer settings and game-instance subsystem, rather than to this module entry point.

## Properties

This class declares no public or protected properties.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Called by the module system during module startup. The implementation is empty and performs no initialization.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Called by the module system during module shutdown. The implementation is empty and performs no cleanup.

## Lifecycle & Usage Notes

The module is registered through `IMPLEMENT_MODULE(FLimenModalsModule, LimenModals)`. Application code should use `ULimenModalsSubsystem` to request modal widgets; it does not need to instantiate or invoke this module class directly.

## Related
* [Parent System](limen-modals-system-modal-dialogs.md)
* [Quick Start](limen-modals-quickstart-modal-dialogs.md)