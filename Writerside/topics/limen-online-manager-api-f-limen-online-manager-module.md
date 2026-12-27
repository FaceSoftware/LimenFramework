# FLimenOnlineManagerModule

 | |
 :--- | :--- |
 **Module** | `LimenOnlineManager` |
 **Header** | `#include "LimenOnlineManager.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenOnlineManagerModule` is the Unreal module entry point for `LimenOnlineManager`. The module implementation registers this class through `IMPLEMENT_MODULE`, allowing Unreal's module manager to invoke its startup and shutdown hooks. Runtime lobby behavior is owned by the game-instance subsystem rather than by this module class.

## Functions

### `StartupModule()`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** `C++ only`; overrides `IModuleInterface::StartupModule`.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** The current implementation is empty; it performs no module-specific initialization.

### `ShutdownModule()`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** `C++ only`; overrides `IModuleInterface::ShutdownModule`.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** The current implementation is empty; it performs no module-specific cleanup.

## Lifecycle & Usage Notes

Unreal's module manager invokes the startup and shutdown hooks around the module's loaded lifetime. This type has no properties and should not be instantiated by gameplay code. Its empty hooks do not register the Steam subsystem or control its callback lifecycle; those responsibilities belong to `ULimenSteamOnlineManager`.

## Related
* [Module Overview](limen-online-manager-overview.md)
* [Steam Online Manager](limen-online-manager-api-u-limen-steam-online-manager.md)
* [Steam Lobby Management](limen-online-manager-system-steam-lobby-management.md)