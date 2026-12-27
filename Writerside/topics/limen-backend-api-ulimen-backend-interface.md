# ULimenBackendInterface

 | |
 :--- | :--- |
 **Module** | `LimenBackend` |
 **Header** | `#include "Interfaces/LimenBackendInterface.h"` |
 **Inherits** | `UInterface` |
 **Reflection** | `UINTERFACE()` |

## Purpose & Role

`ULimenBackendInterface` is the Unreal reflection wrapper paired with the C++ contract [`ILimenBackendInterface`](limen-backend-api-ilimen-backend-interface.md). It allows backend implementation classes to be represented by Unreal's reflection-aware class and interface types. In this module it is referenced by the `MustImplement` metadata on `FBackendDefinition::Class`, and the subsystem wraps instantiated objects as `TScriptInterface<ILimenBackendInterface>`.

This wrapper declares no operations itself. Implementations inherit the C++ `ILimenBackendInterface`; use that interface page for the configuration, getters, and asynchronous request contract.

## Lifecycle & Usage Notes

The subsystem creates the configured UObject and checks that its `TScriptInterface` is valid before initialization. The reflected wrapper is not itself a backend instance and has no separate runtime lifecycle.

## Related
* [Backend Bridge](limen-backend-system-backend-bridge.md)
* [Quick Start](limen-backend-quickstart-backend-bridge.md)
* [`ILimenBackendInterface`](limen-backend-api-ilimen-backend-interface.md)
* [`FBackendDefinition`](limen-backend-api-f-backend-definition.md)