# FLimenTypeRegistry

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "LimenCore.h"` |
| **Inherits** | Plain C++ class |
| **Reflection** | Plain C++ |

## Purpose & Role

`FLimenTypeRegistry` assigns a nonzero `uint32` identity to each C++ type on first use. `FLimenPolymorphicData` uses the ID to detect whether a stored byte payload can be extracted as a requested type. The counter is shared as a static atomic; IDs identify types inside the loaded module/binary environment and are not an application-level schema/version system.

## Properties

The inline static atomic `TypeCounter` is private and begins at zero; there are no public/protected data members.

## Functions

### `GetTypeID`
```cpp
template<typename T>
static uint32 GetTypeID();
```
* **Specifiers:** C++ static template.
* **Parameters:** `T` is the type to identify.
* **Returns:** Nonzero ID for `T`.
* **Behavior:** A function-local static ID is initialized by atomically incrementing the shared counter once for each instantiated `T`, then returned on later calls.

## Lifecycle & Usage Notes

IDs depend on type-template instantiation and runtime module context; do not persist them as stable cross-version or cross-process type tags. The registry does not store type names or validate payload schema.

## Related
* [Core Utilities](limen-core-system-core-utilities.md)
* [Quick Start](limen-core-quickstart-core-utilities.md)
* [`FLimenPolymorphicData`](limen-core-api-flimen-polymorphic-data.md)