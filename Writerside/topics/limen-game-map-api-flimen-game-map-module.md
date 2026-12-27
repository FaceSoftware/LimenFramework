# FLimenGameMapModule

 | |
 :--- | :--- |
 **Module** | `LimenGameMap` |
 **Header** | `#include "LimenGameMap.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenGameMapModule` is the Unreal module interface implementation registered as the entry point for the `LimenGameMap` module. The engine's module manager owns its startup and shutdown lifecycle; consumers do not instantiate it to access minimap functionality. The gameplay-facing API is provided by `ULimenMinimapComponent`.

The current implementation intentionally performs no work in either lifecycle hook. It does not create subsystems, register delegates, or hold module state, so loading or unloading this module has no additional behavior implemented by this class.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override of `IModuleInterface::StartupModule`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. Unreal calls this hook when the module starts; this class currently performs no initialization.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override of `IModuleInterface::ShutdownModule`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. Unreal calls this hook when the module shuts down; this class currently performs no cleanup.

## Lifecycle & Usage Notes

`IMPLEMENT_MODULE(FLimenGameMapModule, LimenGameMap)` registers this class as the module implementation. The Unreal module manager invokes `StartupModule` and `ShutdownModule`; game code that needs a minimap should use `ULimenMinimapComponent` rather than create or query an `FLimenGameMapModule` instance. The class declares no properties or delegates.

## Related
* [Minimap System](limen-game-map-system-minimap.md)
* [Minimap Quick Start](limen-game-map-quickstart-minimap.md)
* [`ULimenMinimapComponent` API Reference](limen-game-map-api-ulimen-minimap-component.md)
* [Module Overview](limen-game-map-overview.md)