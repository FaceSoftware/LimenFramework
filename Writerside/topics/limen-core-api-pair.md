# FPair

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintLibraries/LimenCoreStatics.h"` |
| **Inherits** | Plain reflected struct |
| **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FPair` is a minimal Blueprint-friendly two-float value type. It has no behavior beyond storing the two values and is useful when an API needs to pass a pair together without introducing a domain-specific struct.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `A` | `float` | `0.f` | `EditAnywhere, BlueprintReadWrite` | First value. |
| `B` | `float` | `0.f` | `EditAnywhere, BlueprintReadWrite` | Second value. |

## Functions

### `FPair`
```cpp
FPair();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Initializes both `A` and `B` to zero.

## Lifecycle & Usage Notes

The struct is a value type with no ownership or lifecycle hooks. It is not a two-dimensional vector; its fields have no built-in interpretation.

## Related
* [Core Utilities](limen-core-system-core-utilities.md)
* [Quick Start](limen-core-quickstart-core-utilities.md)