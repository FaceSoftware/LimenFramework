# EDynamicParameterType

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Utils/BlueprintUtils.h"` |
| **Inherits** | `uint8` enum class |
| **Reflection** | `UENUM()` |

## Purpose & Role

`EDynamicParameterType` identifies the value representation used by [`FLimenDynamicParameter`](limen-core-api-flimen-dynamic-parameter.md). It distinguishes floating-point, integer, and string defaults; it does not itself store or convert a value. The enum is reflected by Unreal, but it is not marked `BlueprintType` in this header.

## Properties

This enum has no instance properties.

## Values

| Value | Numeric value | Meaning |
| :--- | :--- | :--- |
| `Float` | `0` | A floating-point parameter. |
| `Int` | `1` | An integer parameter. |
| `String` | `2` | A string parameter; also the default type in `FLimenDynamicParameter`. |

## Functions

The enum declares no functions.

## Lifecycle & Usage Notes

The value is metadata: `FLimenDynamicParameter::DefaultValue` remains an `FString` for all three variants. Consumers must interpret that text according to `Type`; this enum does not parse or validate it.

## Related
* [Core Utilities](limen-core-system-core-utilities.md)
* [Quick Start](limen-core-quickstart-core-utilities.md)
* [`FLimenDynamicParameter`](limen-core-api-flimen-dynamic-parameter.md)