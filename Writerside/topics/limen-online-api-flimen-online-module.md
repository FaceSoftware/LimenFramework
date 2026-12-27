# FLimenOnlineModule

 | |
 :--- | :--- |
 **Module** | `LimenOnline` |
 **Header** | `#include "LimenOnline.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenOnlineModule` is the LimenOnline module's Unreal Engine module-interface implementation. `IMPLEMENT_MODULE(FLimenOnlineModule, LimenOnline)` registers it as the entry point for the `LimenOnline` module. The class provides the module startup and shutdown hooks; it does not expose online services or own module state.

The module currently has no setup work to perform. Its lifecycle methods are empty, so loading the module does not initialize an additional service and shutting it down does not require caller-managed cleanup.

## Properties

This module entry-point class declares no properties or member state.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```

* **Specifiers:** C++ only; overrides `IModuleInterface::StartupModule`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Called by the module system after the module is loaded. The current implementation has an empty body: it does not allocate state, register callbacks, or initialize services.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```

* **Specifiers:** C++ only; overrides `IModuleInterface::ShutdownModule`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Called by the module system during shutdown, before the module is unloaded when dynamic unloading applies. The current implementation has an empty body and performs no cleanup.

## Lifecycle & Usage Notes

The Unreal module system creates and manages the module instance and invokes its lifecycle hooks; game code should not instantiate `FLimenOnlineModule` or call these methods directly. There are no UObject or garbage-collection concerns in this class. Its current no-op lifecycle does not establish ordering or state requirements for the static utilities.

## Related

* [Module Overview](limen-online-module-overview.md)