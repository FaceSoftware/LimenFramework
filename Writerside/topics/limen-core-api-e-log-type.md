# ELogType

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintLibraries/LimenCoreStatics.h"` |
| **Inherits** | `uint8` enum class |
| **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

`ELogType` selects the severity used by `ULimenCoreStatics::LimenLog` and `StaticLimenLog`. Severity also determines the default on-screen message color and duration when screen printing is enabled.

## Values

| Value | Meaning |
| :--- | :--- |
| `Log` | Informational log. |
| `Warning` | Warning log. |
| `Error` | Error log. |
| `None` | Hidden enum value; it is not an implemented no-op mode and falls through to `checkNoEntry()` in the logging functions. |

## Lifecycle & Usage Notes

Use one of the three supported severities. Screen output is compiled out in shipping builds; the logging call still writes to Unreal's log category. See [ULimenCoreStatics](limen-core-api-limen-core-statics.md).

## Related
* [Core Utilities](limen-core-system-core-utilities.md)
* [Quick Start](limen-core-quickstart-core-utilities.md)