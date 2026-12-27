# ELimenComparisonOperator

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintLibraries/LimenCoreStatics.h"` |
| **Inherits** | `uint8` enum class |
| **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

This enum provides comparison choices for Blueprint-driven value checks. It is declared in the core statics header, but the inspected LimenCore implementation contains no function that consumes it; callers decide how to evaluate the selected operation.

## Values

| Value | Meaning |
| :--- | :--- |
| `GreaterThan` | Left value is greater than right value. |
| `LessThan` | Left value is less than right value. |
| `Equal` | Values are equal. |
| `NotEqual` | Values differ. |
| `GreaterThanOrEqualTo` | Left value is greater than or equal to right value. |
| `LessThanOrEqualTo` | Left value is less than or equal to right value. |

## Lifecycle & Usage Notes

This is a selector enum only; no comparison dispatch or numeric-type conversion is supplied by the enum itself.

## Related
* [Core Utilities](limen-core-system-core-utilities.md)
* [Quick Start](limen-core-quickstart-core-utilities.md)