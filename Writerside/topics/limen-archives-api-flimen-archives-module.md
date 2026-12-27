# FLimenArchivesModule

| |
| :--- | :--- |
| **Module** | `LimenArchives` |
| **Header** | `#include "LimenArchives.h"` |
| **Inherits** | `IModuleInterface` |
| **Reflection** | Plain C++ |

## Purpose & Role

`FLimenArchivesModule` is the Unreal module implementation class registered for the `LimenArchives` module. The module manager invokes its startup and shutdown overrides at module lifecycle boundaries.

The implementation currently performs no initialization or cleanup in either hook. Archive data, storage, and pickups are managed by their own reflected classes; this module class does not expose additional state or perform runtime archive work.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** The implementation is empty; it performs no module startup registration or initialization.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** The implementation is empty; it performs no module shutdown cleanup.

## Lifecycle & Usage Notes

- `IMPLEMENT_MODULE(FLimenArchivesModule, LimenArchives)` registers this class as the implementation of the module. The Unreal module manager owns invocation of the lifecycle hooks.
- There are no class-declared properties, delegates, or custom lifecycle side effects to configure.

## Related

* [Module Overview](limen-archives-overview.md)
* [Archive Collection System](limen-archives-system-archive-collection.md)