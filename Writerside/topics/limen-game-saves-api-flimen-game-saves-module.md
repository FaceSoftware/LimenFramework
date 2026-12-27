# FLimenGameSavesModule

 | |
 :--- | :--- |
 **Module** | `LimenGameSaves` |
 **Header** | `#include "LimenGameSaves.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenGameSavesModule` is the Unreal module entry class registered for the `LimenGameSaves` module. Unreal's module manager invokes its startup and shutdown overrides as the module is loaded and unloaded. The game-save subsystem and settings are instantiated by Unreal's subsystem and settings frameworks rather than explicitly registered here.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty. The module currently performs no explicit registration or startup work.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty. The module currently performs no explicit cleanup during shutdown.

## Lifecycle & Usage Notes

The implementation registers this class with `IMPLEMENT_MODULE(FLimenGameSavesModule, LimenGameSaves)`. Do not instantiate it directly; module loading controls its lifetime. Both overrides are currently no-ops.

## Related
* [Module Overview](limen-game-saves-overview.md)