# FProceduralMeshModule

| | |
| :--- | :--- |
| **Module** | `ProceduralMesh` |
| **Header** | `#include "ProceduralMesh.h"` |
| **Inherits** | `IModuleInterface` |
| **Reflection** | Plain C++ |

## Purpose & Role

`FProceduralMeshModule` is the Unreal module interface implementation registered for the `ProceduralMesh` module. Unreal's module manager creates and manages the module instance; gameplay code should use the module's public component types rather than instantiate this class directly.

The implementation provides the required module startup and shutdown hooks but performs no module-specific initialization or cleanup. Component setup and instance generation are handled by the component classes, independently of these hooks.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```

* **Specifiers:** `IModuleInterface` override; C++ only
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Empty implementation. Loading `ProceduralMesh` performs no additional module-specific initialization here.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```

* **Specifiers:** `IModuleInterface` override; C++ only
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Empty implementation. Unloading the module performs no additional module-specific cleanup here.

## Lifecycle & Usage Notes

`IMPLEMENT_MODULE(FProceduralMeshModule, ProceduralMesh)` registers this type as the module implementation. The module manager invokes its lifecycle hooks; consumers do not need to create an instance or call these methods. The class declares no properties, delegates, or events.

## Related

* [ProceduralMesh Module Overview](procedural-mesh-overview.md)