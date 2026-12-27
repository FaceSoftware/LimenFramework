# FLimenHintsModule

 | |
 :--- | :--- |
 **Module** | `LimenHints` |
 **Header** | `#include "LimenHints.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenHintsModule` is the Unreal module implementation registered for the `LimenHints` module. It provides the module startup and shutdown hooks. The current implementation does no additional setup or cleanup in either hook; the hint objects, managers, triggers, and widgets own their runtime behavior independently.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** `C++ only`, override
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** The implementation is empty; it performs no startup registration or initialization.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** `C++ only`, override
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** The implementation is empty; it performs no shutdown cleanup.

## Lifecycle & Usage Notes

Unreal's module manager instantiates this class through `IMPLEMENT_MODULE(FLimenHintsModule, LimenHints)`. Game code normally does not construct or call the module implementation directly. There are no module-specific properties or delegates.

## Related
* [LimenHints Module Overview](limen-hints-overview.md)