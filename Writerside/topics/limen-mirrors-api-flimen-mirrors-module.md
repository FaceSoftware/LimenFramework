# FLimenMirrorsModule

 | |
 :--- | :--- |
 **Module** | `LimenMirrors` |
 **Header** | `#include "LimenMirrors.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenMirrorsModule` is the Unreal module-manager entry point for the `LimenMirrors` runtime module. `IMPLEMENT_MODULE(FLimenMirrorsModule, LimenMirrors)` registers the class against the `LimenMirrors` module name, allowing Unreal's module manager to invoke its lifecycle methods.

The class currently has no module-level setup or cleanup behavior: both lifecycle overrides have empty bodies. Component construction, render-target binding, and camera reflection are handled by [`ALimenSceneCaptureMirror`](limen-mirrors-api-alimen-scene-capture-mirror.md), not by this module class. It declares no properties or delegates.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The module manager calls this lifecycle hook when the module starts. The implementation is empty; it registers no services, resources, or callbacks.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The module manager calls this lifecycle hook when the module shuts down. The implementation is empty and performs no explicit cleanup or state release.

## Lifecycle & Usage Notes

Unreal creates and manages the module instance through the `IMPLEMENT_MODULE` registration. Game code should not construct this class or call its lifecycle hooks directly. The class has no module-owned state to initialize or release, and it is not declared with a `LimenMirrors` export macro.

## Related
* [Module Overview](limen-mirrors-overview.md)
* [`ALimenSceneCaptureMirror`](limen-mirrors-api-alimen-scene-capture-mirror.md)