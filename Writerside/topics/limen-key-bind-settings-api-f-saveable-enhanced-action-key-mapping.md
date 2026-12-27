# FSaveableEnhancedActionKeyMapping

 | |
 :--- | :--- |
 **Module** | `LimenKeyBindSettings` |
 **Header** | `#include "Settings/LimenKeyBind.h"` |
 **Inherits** | `FEnhancedActionKeyMapping` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

This wrapper provides a serializable representation of an Enhanced Input action-key mapping for the applied value saved by `ULimenKeyBind`. It retains the base mapping data and writes the `FKey` as an `FName`, allowing the key to be reconstructed without serializing `FKey` internals directly.

It is a data type used by the setting's save path, not a separate runtime mapping context or an input handler.

## Properties

The struct declares no additional public or protected member variables beyond those inherited from `FEnhancedActionKeyMapping`.

## Functions

### `FSaveableEnhancedActionKeyMapping`
```cpp
FSaveableEnhancedActionKeyMapping() = default;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A default-constructed wrapper.
* **Behavior:** Uses the default construction behavior of the base mapping.

### `FSaveableEnhancedActionKeyMapping`
```cpp
explicit FSaveableEnhancedActionKeyMapping(const FEnhancedActionKeyMapping& InKeyMapping);
```
* **Specifiers:** C++ only; `explicit`
* **Parameters:** `InKeyMapping` — Mapping copied into the wrapper's base subobject.
* **Returns:** A wrapper initialized from the supplied mapping.
* **Behavior:** Copy-constructs its `FEnhancedActionKeyMapping` base from the argument.

### `Serialize`
```cpp
void Serialize(FArchive& Ar);
```
* **Specifiers:** C++ only
* **Parameters:** `Ar` — Archive being saved to or loaded from.
* **Returns:** Nothing.
* **Behavior:** On save, writes `Key.GetFName()` to the archive. On load, reads an `FName` and assigns `Key = FKey(TempName)`. Other mapping fields are not serialized by this function.

## Lifecycle & Usage Notes

`ULimenKeyBind::Serialize` first calls its parent serializer, then calls this serializer for `AppliedKeyMappingCopy`. `ULimenKeyBind::PostDataLoaded` copies that loaded applied mapping into the current mapping before the setting is reapplied to its live mapping.

## Related
* [Key Bindings System](limen-key-bind-settings-system-key-bindings.md)
* [Key Bindings Quick Start](limen-key-bind-settings-quickstart-key-bindings.md)
* [`ULimenKeyBind` API Reference](limen-key-bind-settings-api-ulimen-key-bind.md)