# FLimenLevelsModule

| |
:--- | :--- |
**Module** | `LimenLevels` |
**Header** | `#include "LimenLevels.h"` |
**Inherits** | `IModuleInterface` |
**Reflection** | Plain C++ |

## Purpose & Role

`FLimenLevelsModule` is the Unreal module implementation registered for the `LimenLevels` module. It provides the module startup and shutdown hooks required by `IModuleInterface`; level configuration and travel behavior live in the settings class and game-instance subsystem, not in this module class.

## Properties

The class declares no properties.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Called when Unreal loads the module. The implementation is empty and performs no startup work.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Called when Unreal unloads the module. The implementation is empty and performs no shutdown work.

## Lifecycle & Usage Notes

The Unreal module manager constructs and invokes this class through the module lifecycle; game code does not normally instantiate it directly. The translation unit registers it with `IMPLEMENT_MODULE(FLimenLevelsModule, LimenLevels)`. No additional initialization order or retained state is implemented here.

## Related

* [Module Overview](limen-levels-overview.md)
* [Level Configuration](limen-levels-system-level-configuration.md)
* [Quick Start: Level Configuration](limen-levels-quickstart-level-configuration.md)
* [Level Travel](limen-levels-system-level-travel.md)
* [Quick Start: Level Travel](limen-levels-quickstart-level-travel.md)