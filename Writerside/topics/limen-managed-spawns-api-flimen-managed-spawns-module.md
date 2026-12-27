# FLimenManagedSpawnsModule

 | |
 :--- | :--- |
 **Module** | `LimenManagedSpawns` |
 **Header** | `#include "LimenManagedSpawns.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenManagedSpawnsModule` is the Unreal module interface implementation registered for the `LimenManagedSpawns` module. Unreal's module manager owns loading and unloading it; game code does not normally instantiate it directly. It does not initialize spawners, register services, or perform module-specific work at startup or shutdown.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. Loading this module does not automatically start either spawning system or register additional state.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty; there is no module-owned runtime state to clean up here.

## Lifecycle & Usage Notes

Unreal's module manager creates and calls this interface when the module loads and unloads. Spawning is driven separately by `ALimenAtomicSpawnManager` calls or by starting a `ULimenDynamicSpawnerComponent` timer; loading `LimenManagedSpawns` alone has no spawning side effects.

## Related
* [Module Overview](limen-managed-spawns-overview.md)