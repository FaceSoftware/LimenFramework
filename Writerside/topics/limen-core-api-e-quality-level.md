# EQualityLevel

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintLibraries/LimenGraphicSettingsLibrary.h"` |
| **Inherits** | Unscoped enum (integer values) |
| **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

`EQualityLevel` represents graphics scalability presets using the integer levels understood by `UGameUserSettings`. [`FQualityLevelData`](limen-core-api-f-quality-level-data.md) wraps these values with text for UI use, and [`ULimenGraphicSettingsLibrary`](limen-core-api-limen-graphic-settings-library.md) reads and applies them.

## Values

| Value | Numeric value | Meaning |
| :--- | :--- | :--- |
| `Undefined` | `-2` | Not resolved/recognized. |
| `Custom` | `-1` | User-defined custom quality. |
| `Low` | `0` | Low preset. |
| `Medium` | `1` | Medium preset. |
| `High` | `2` | High preset. |
| `Epic` | `3` | Epic preset. |
| `Cinematic` | `4` | Cinematic preset. |
| `MAX` | Implicit after `Cinematic` | Hidden sentinel; not a valid quality setting. |

## Lifecycle & Usage Notes

The engine quality APIs expect the integer values shown. Parsing/setting string values is implemented by `FQualityLevelData` and the graphics settings library rather than by this enum.

## Related
* [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
* [Quick Start](limen-core-quickstart-graphics-and-pso.md)
* [`FQualityLevelData`](limen-core-api-f-quality-level-data.md)