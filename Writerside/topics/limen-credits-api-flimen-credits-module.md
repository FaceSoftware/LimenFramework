# FLimenCreditsModule

| |
:--- | :--- |
**Module** | `LimenCredits` |
**Header** | `#include "LimenCredits.h"` |
**Inherits** | `IModuleInterface` |
**Reflection** | Plain C++ |

## Purpose & Role

`FLimenCreditsModule` is the Unreal module entry point for `LimenCredits`. The module manager creates and registers it through the `IMPLEMENT_MODULE(FLimenCreditsModule, LimenCredits)` definition in `LimenCredits.cpp` and calls its lifecycle hooks as the module is loaded and unloaded.

The class currently performs no initialization or cleanup. It does not own the configured credit data, provide a credits UI, or expose a service; the credit data is defined by `ULimenCreditsDeveloperSettings`. Consumers should access that settings type rather than instantiate this module class.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```

* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The module manager calls this hook when the module starts. The implementation is empty, so it currently registers no delegates, initializes no resources, and changes no state.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```

* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The module manager calls this hook before the module shuts down. The implementation is empty and releases no resources.

## Lifecycle & Usage Notes

The Unreal module manager owns the module lifecycle and invokes the hooks; game code does not need to create an `FLimenCreditsModule` instance. Both hooks are currently no-ops, so there is no additional startup-order or teardown work associated with this class.

## Related
* [Module Overview](limen-credits-overview.md)
* [Credits Data System](limen-credits-system-credits-data.md)
* [Credits Data Quick Start](limen-credits-quickstart-credits-data.md)