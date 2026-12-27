# FLimenProceduralGenerationModule

 | |
 :--- | :--- |
 **Module** | `LimenProceduralGeneration` |
 **Header** | `#include "LimenProceduralGeneration.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenProceduralGenerationModule` is the module entry point registered with Unreal's module manager for `LimenProceduralGeneration`. It provides the module startup and shutdown hooks through `IModuleInterface`; it is not a procedural-generation service and does not create or own generation objects. Both hooks are currently empty, so loading this module performs no additional initialization and shutting it down performs no explicit cleanup.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```

* **Specifiers:** C++ only (`virtual`, `override`)
* **Parameters:** None.
* **Returns:** `void`.
* **Behavior:** The module manager calls this hook after the module is loaded. The implementation is empty: it registers no services, delegates, or other state and has no side effects.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```

* **Specifiers:** C++ only (`virtual`, `override`)
* **Parameters:** None.
* **Returns:** `void`.
* **Behavior:** The module manager calls this hook when the module is shutting down; for modules that support dynamic reloading, the implementation notes that this happens before unloading. The current body is empty and performs no cleanup.

## Lifecycle & Usage Notes

The module manager owns the module lifecycle; application code should not instantiate this class or call its hooks directly. The implementation registers this class against the `LimenProceduralGeneration` module name:

```cpp
IMPLEMENT_MODULE(FLimenProceduralGenerationModule, LimenProceduralGeneration)
```

`StartupModule()` and `ShutdownModule()` are extension points for module-level initialization and cleanup, but this module currently uses neither for runtime work.

## Related
* [Parent System](limen-procedural-generation-system-module-lifecycle.md)
* [Quick Start](limen-procedural-generation-quickstart-module-lifecycle.md)