# FLimenDoorsModule

| | |
| :--- | :--- |
| **Module** | `LimenDoors` |
| **Header** | `#include "LimenDoors.h"` |
| **Inherits** | `IModuleInterface` |
| **Reflection** | Plain C++ |

## Purpose & Role

`FLimenDoorsModule` is the Unreal module interface implementation registered for the `LimenDoors` runtime module. Unreal invokes its startup and shutdown hooks as the module is loaded and unloaded. It owns no door or lock runtime state and does not provide a separate service API.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ only; overrides `IModuleInterface::StartupModule`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. Loading the module currently performs no explicit registration or initialization.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ only; overrides `IModuleInterface::ShutdownModule`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty; it releases no module-owned resources.

## Lifecycle & Usage Notes

Unreal's module manager constructs and invokes this module implementation through `IMPLEMENT_MODULE(FLimenDoorsModule, LimenDoors)`. Game code normally does not instantiate it directly. Both lifecycle hooks are currently no-ops.

## Related
* [Module Overview](limen-doors-overview.md)