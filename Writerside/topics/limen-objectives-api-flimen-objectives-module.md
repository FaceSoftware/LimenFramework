# FLimenObjectivesModule

| | |
| :--- | :--- |
| **Module** | `LimenObjectives` |
| **Header** | `#include "LimenObjectives.h"` |
| **Inherits** | `IModuleInterface` |
| **Reflection** | Plain C++ |

## Purpose & Role

`FLimenObjectivesModule` is the Unreal module interface type registered for the `LimenObjectives` runtime module. Unreal invokes its startup and shutdown overrides as the module is loaded and unloaded. The current implementation is intentionally empty: objective creation and runtime behavior are handled by the objective actors, manager, component, and widget rather than module-level initialization.

## Properties

This class declares no public or protected properties.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override of `IModuleInterface`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty implementation. The module comment indicates Unreal calls it after the module is loaded; the exact timing is controlled by module configuration.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override of `IModuleInterface`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty implementation. It performs no explicit resource cleanup before module unload.

## Lifecycle & Usage Notes

The class is instantiated and managed by Unreal's module system through `IMPLEMENT_MODULE(FLimenObjectivesModule, LimenObjectives)`. Game code should not instantiate it directly. The methods currently contain no initialization or teardown behavior.

## Related
* [Module Overview](limen-objectives-overview.md)