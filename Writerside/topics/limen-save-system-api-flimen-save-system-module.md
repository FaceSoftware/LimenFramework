# FLimenSaveSystemModule

 | |
 :--- | :--- |
 **Module** | `LimenSaveSystem` |
 **Header** | `#include "LimenSaveSystem.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ module class |

## Purpose & Role

`FLimenSaveSystemModule` is the Unreal module-manager entry point for the `LimenSaveSystem` runtime module. Unreal invokes its startup and shutdown overrides as the module is loaded and unloaded. The current implementation does not register services or own save data; save behavior is provided by the subsystem and record types.

## Properties

This class declares no properties.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ only; `IModuleInterface` override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. It performs no startup registration or initialization.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ only; `IModuleInterface` override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. It releases no module-owned resources.

## Lifecycle & Usage Notes

The module is registered through `IMPLEMENT_MODULE(FLimenSaveSystemModule, LimenSaveSystem)`. Unreal's module manager owns the lifecycle; game code does not instantiate this class. Its current startup/shutdown methods are intentionally empty, so consumers should use `ULimenSaveSubsystem` for save operations.

## Related
* [LimenSaveSystem Module Overview](limen-save-system-overview.md)
* [Slot Persistence](limen-save-system-system-slot-persistence.md)