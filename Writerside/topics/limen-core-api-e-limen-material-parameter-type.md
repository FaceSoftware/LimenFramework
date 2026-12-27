# ELimenMaterialParameterType

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Utils/BlueprintUtils.h"` |
| **Inherits** | `uint8` enum class |
| **Reflection** | `UENUM(DisplayName="EMaterialParameterType", BlueprintType)` |

## Purpose & Role

`ELimenMaterialParameterType` selects the active storage slot and material setter used by [`FLimenMaterialParameter`](limen-core-api-flimen-material-parameter.md). It covers scalar, vector/color, and texture parameters. The `Invalid` sentinel exists for default/sentinel handling and is hidden from the Unreal enum picker.

## Properties

This enum has no instance properties.

## Values

| Value | Numeric value | Meaning |
| :--- | :--- | :--- |
| `Invalid` | `0` | Hidden sentinel; not a valid value for applying a parameter. |
| `Scalar` | `1` | Floating-point scalar parameter. |
| `Vector` | `2` | `FLinearColor` parameter, used for color and vector-like data. |
| `Texture` | `3` | `UTexture` parameter. |

## Functions

The enum declares no functions.

## Lifecycle & Usage Notes

`FLimenMaterialParameter::Set` checks that values match this selected type. A mismatch triggers an `ensureAlways` diagnostic, but the write still proceeds. The current `FLimenMaterialParameter::Get` implementation cannot be instantiated for any type because its trailing dependent `static_assert` is outside the `if constexpr` branches; see that type's API page.

## Related
* [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
* [Quick Start](limen-core-quickstart-graphics-and-pso.md)
* [`FLimenMaterialParameter`](limen-core-api-flimen-material-parameter.md)