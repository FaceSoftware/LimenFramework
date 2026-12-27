# FLimenCinematicsModule

 | |
 :--- | :--- |
 **Module** | `LimenCinematics` |
 **Header** | `#include "LimenCinematics.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ module class |

## Purpose & Role

`FLimenCinematicsModule` is the Unreal module interface implementation registered for the `LimenCinematics` runtime module. It provides the module startup and shutdown entry points required by `IModuleInterface`; the current implementation performs no additional registration or teardown work.

Consumers generally do not instantiate this class directly. Unreal's module system constructs and manages it through `IMPLEMENT_MODULE`; gameplay code should use the actor and component types in this module rather than treating the module object as a runtime cinematic manager.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty in this implementation. It does not register settings, subsystems, delegates, or other module services.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty in this implementation; there is no module-owned runtime state to release here.

## Lifecycle & Usage Notes

- `IMPLEMENT_MODULE(FLimenCinematicsModule, LimenCinematics)` registers this class with Unreal's module manager.
- Unreal calls the module lifecycle methods; game code should not manually construct or invoke them.
- Cinematic view control and Level Sequence playback are owned by the module's actor/component types, not by this module class.

## Related
* [LimenCinematics Module Overview](limen-cinematics-overview.md)