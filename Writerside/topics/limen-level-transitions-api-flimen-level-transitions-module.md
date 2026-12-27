# FLimenLevelTransitionsModule

 | |
 :--- | :--- |
 **Module** | `LimenLevelTransitions` |
 **Header** | `#include "LimenLevelTransitions.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenLevelTransitionsModule` is the Unreal module implementation class registered for the `LimenLevelTransitions` module. It provides the module startup and shutdown hooks required by `IModuleInterface`. The class has no export annotation and contains no module-level setup; runtime loading-screen behavior belongs to `ULimenLevelTransitionSubsystem` and its selected liaison, not this module object.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty implementation; module load performs no additional startup work.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty implementation; module unload performs no additional shutdown work.

## Lifecycle & Usage Notes

Unreal's module manager constructs/manages this implementation through the `IMPLEMENT_MODULE(FLimenLevelTransitionsModule, LimenLevelTransitions)` registration in the module's implementation file. It is not the loading-screen service entry point and application code should query `ULimenLevelTransitionSubsystem` rather than instantiate this class.

## Related
* [Module Overview](limen-level-transitions-overview.md)
* [Loading Screens System](limen-level-transitions-system-loading-screen.md)
* [Level Transition Subsystem API](limen-level-transitions-api-ulimen-level-transition-subsystem.md)