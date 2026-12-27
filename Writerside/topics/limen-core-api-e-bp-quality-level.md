# EBPQualityLevel

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Utils/BlueprintUtils.h"` |
| **Inherits** | `uint8` enum class |
| **Reflection** | `UENUM()` |

## Purpose & Role

`EBPQualityLevel` represents the five standard Unreal scalability presets and is used by [`FBPQualityLevels`](limen-core-api-fbp-quality-levels.md) to create a complete set of engine quality settings from one preset. Its integer values align with the engine scalability level convention. It is reflected by Unreal but is not marked `BlueprintType` in this declaration.

## Properties

This enum has no instance properties.

## Values

| Value | Numeric value | Meaning |
| :--- | :--- | :--- |
| `Low` | `0` | Lowest standard preset. |
| `Medium` | `1` | Medium preset. |
| `High` | `2` | High preset. |
| `Epic` | `3` | Epic preset. |
| `Cinematic` | `4` | Highest preset. |

## Functions

The enum declares no functions.

## Lifecycle & Usage Notes

The values are converted to `int32` when passed to `Scalability::FQualityLevels::SetFromSingleQualityLevel`. Keep these numeric assignments aligned with Unreal's scalability presets when extending or serializing the enum.

## Related
* [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
* [Quick Start](limen-core-quickstart-graphics-and-pso.md)
* [`FBPQualityLevels`](limen-core-api-fbp-quality-levels.md)