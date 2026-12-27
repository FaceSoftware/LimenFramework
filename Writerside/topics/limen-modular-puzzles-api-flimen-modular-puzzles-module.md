# FLimenModularPuzzlesModule

 | |
 :--- | :--- |
 **Module** | `LimenModularPuzzles` |
 **Header** | `#include "LimenModularPuzzles.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ module interface implementation |

## Purpose & Role

`FLimenModularPuzzlesModule` is the Unreal module implementation registered for the `LimenModularPuzzles` module. It provides the module startup and shutdown hooks required by `IModuleInterface`. Its current implementation contains no puzzle-system initialization or cleanup; the puzzle components and data asset operate through normal Unreal object lifecycles.

Developers consuming the module do not instantiate this class directly. Unreal's module manager creates and manages it according to the plugin/module loading configuration.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** The implementation is empty; it performs no startup registration or initialization.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** The implementation is empty; it performs no explicit cleanup.

## Lifecycle & Usage Notes

The module is registered with `IMPLEMENT_MODULE(FLimenModularPuzzlesModule, LimenModularPuzzles)`. The module manager invokes its lifecycle hooks; game code should use the public puzzle components and `UPuzzleDefinition`, not call these hooks or construct the module implementation itself.

## Related
* [Module Overview](limen-modular-puzzles-overview.md)