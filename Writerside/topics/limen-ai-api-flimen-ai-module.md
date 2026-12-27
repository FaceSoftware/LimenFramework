# FLimenAIModule

| | |
| :--- | :--- |
| **Module** | `LimenAI` |
| **Header** | `#include "LimenAI.h"` |
| **Inherits** | `IModuleInterface` |
| **Reflection** | Plain C++ |

## Purpose & Role

`FLimenAIModule` is the Unreal module interface implementation registered for the `LimenAI` module. Unreal's module manager instantiates it through `IMPLEMENT_MODULE`; game code does not need to construct it directly. The class currently provides no registration, global state, or startup/shutdown work. AI senses and Behavior Tree nodes are discovered through Unreal reflection rather than manual module registration.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Called by the module manager during startup. The implementation is empty.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Called by the module manager during shutdown. The implementation is empty and performs no cleanup.

## Lifecycle & Usage Notes

The Unreal module manager owns the module lifecycle and calls `StartupModule` and `ShutdownModule`. Neither method registers the sense classes, Behavior Tree nodes, delegates, or other resources; class discovery is handled by the reflection system.

## Related

* [LimenAI Module Overview](limen-ai-overview.md)