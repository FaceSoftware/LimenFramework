# FLimenModule

| | |
| :--- | :--- |
| **Module** | `Limen` |
| **Header** | `#include "Limen.h"` |
| **Inherits** | `IModuleInterface` |
| **Reflection** | Plain C++ |

## Purpose & Role

`FLimenModule` is the Unreal Engine module-interface implementation for the `Limen` runtime module. Unreal's module manager owns this implementation; game code should not instantiate it directly.

The class currently provides only the standard startup and shutdown overrides. Their implementations are empty, so this module class does not register systems, retain resources, or provide a separate runtime service.

## Properties

This class declares no public or protected properties or member variables.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```

* **Specifiers:** C++ override of `IModuleInterface::StartupModule`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. It performs no registration, resource allocation, or other module-specific startup work.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```

* **Specifiers:** C++ override of `IModuleInterface::ShutdownModule`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. Unreal may call it before unloading the module, including during shutdown or dynamic reload. No module-owned cleanup is currently performed.

## Lifecycle & Usage Notes

The module is bound to the `Limen` module name by `IMPLEMENT_MODULE(FLimenModule, Limen)` in the private module implementation. Unreal's module manager calls the interface hooks as part of the module lifecycle; ordinary gameplay code should use public runtime APIs such as `ULimenGameInstance` rather than invoke the hooks directly. Both hooks are currently empty, so this module class adds no startup or teardown behavior of its own.

## Related

* [Parent System](limen-system-runtime-foundations.md)
* [Quick Start](limen-quickstart-runtime-foundations.md)