# FLimenInteractionModule

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "LimenInteraction.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ module class |

## Purpose & Role

`FLimenInteractionModule` is the Unreal module entry point for the `LimenInteraction` runtime module. Unreal's module manager calls its startup and shutdown hooks when loading and unloading the module. The class currently performs no system registration or other work in either hook; module initialization is handled by the engine's module lifecycle and the module's actor/components are initialized when their owners are created.

## Properties

No properties or member variables are declared.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** `IModuleInterface` override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty implementation. Unreal invokes it after the module is loaded; the module class registers no callbacks or global state here.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** `IModuleInterface` override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty implementation. It performs no explicit cleanup before module unload.

## Lifecycle & Usage Notes

Do not instantiate this class directly; Unreal's module manager owns its lifetime through `IMPLEMENT_MODULE(FLimenInteractionModule, LimenInteraction)`. No thread, UObject or subsystem ownership is introduced by the empty hooks.

## Related
* [LimenInteraction Module Overview](limen-interaction-module-overview.md)