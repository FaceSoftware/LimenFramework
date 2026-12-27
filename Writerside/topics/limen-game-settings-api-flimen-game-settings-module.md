# FLimenGameSettingsModule

 | |
 :--- | :--- |
 **Module** | `LimenGameSettings` |
 **Header** | `#include "LimenGameSettings.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenGameSettingsModule` is the Unreal module entry point registered for `LimenGameSettings`. It supplies the module lifecycle callbacks required by `IModuleInterface`; it does not construct settings, register setting classes, or own runtime settings state. Those operations are handled by `ULimenGameSettingsSubsystem` and its configured setting objects.

The current implementation leaves both lifecycle callbacks empty. The class therefore exists as the module registration point, while the feature's runtime work is delegated to the subsystem rather than performed during module startup or shutdown.

## Properties

This class declares no properties or member variables.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ only; overrides `IModuleInterface::StartupModule`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation has an empty body and performs no startup work.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ only; overrides `IModuleInterface::ShutdownModule`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation has an empty body and releases no module-owned resources.

## Lifecycle & Usage Notes

Unreal's module manager constructs and invokes this module through `IMPLEMENT_MODULE(FLimenGameSettingsModule, LimenGameSettings)` in the implementation file. Since neither callback performs work, settings setup should be understood through the game-settings subsystem rather than through this module class. There are no class-owned resources, delegates, or thread-affinity rules in this implementation.

## Related

* [Module Overview](limen-game-settings-overview.md)