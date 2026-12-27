# FLimenSerialization

 | |
 :--- | :--- |
 **Module** | `LimenSaveSystem` |
 **Header** | `#include "Subsystems/LimenSaveSubsystem.h"` |
 **Inherits** | None |
 **Reflection** | Plain C++ helper class |

## Purpose & Role

`FLimenSerialization` provides static helpers for representing booleans as compact `FName` values and converting them back. It has no instance state and is independent of slot persistence and record capture; callers use the methods directly where a boolean needs this name-based representation.

## Properties

This class declares no properties.

## Functions

### `BoolToName`
```cpp
FORCEINLINE static FName BoolToName(const bool bValue);
```
* **Specifiers:** C++ only; `FORCEINLINE`, static.
* **Parameters:** `bValue` — boolean value.
* **Returns:** `FName("1")` for `true`, or `FName("0")` for `false`.
* **Behavior:** Selects the corresponding one-character numeric name; it does not allocate or access save-system state.

### `NameToBool`
```cpp
FORCEINLINE static bool NameToBool(const FName& Value);
```
* **Specifiers:** C++ only; `FORCEINLINE`, static.
* **Parameters:** `Value` — name to convert.
* **Returns:** The result of `Value.ToString().ToBool()`.
* **Behavior:** Converts the name to an `FString` and delegates interpretation to Unreal's `FString::ToBool`. The compact encoding produced by `BoolToName` is `"1"`/`"0"`.

## Lifecycle & Usage Notes

Both helpers are inline and static, so no object construction or subsystem lookup is needed. Use the `BoolToName` encoding for values that will be read back with `NameToBool`; arbitrary names follow `FString::ToBool` behavior rather than a custom validation/error path.

## Related
* [Object and Actor Serialization](limen-save-system-system-object-serialization.md)
* [Module Overview](limen-save-system-overview.md)