# EMinimalWorldTypes

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintLibraries/LimenCoreStatics.h"` |
| **Inherits** | `uint8` enum class |
| **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

This reduced enum is returned by `ULimenCoreStatics::GetWorldType` for Blueprint-friendly world classification. It mirrors the world kinds handled explicitly by the implementation and avoids exposing the engine's full world-type enum as the function result.

## Values

| Value | Meaning |
| :--- | :--- |
| `Untyped` | Engine `None` world type. |
| `Game` | Game world. |
| `Editor` | Editor world. |
| `PIE` | Play In Editor world. |
| `EditorPreview` | Editor preview world. |
| `GamePreview` | Game preview world. |
| `GameRPC` | Minimal game RPC world. |
| `Inactive` | Loaded editor world not currently being edited. |

## Lifecycle & Usage Notes

`GetWorldType` requires a usable `GEngine` and a resolvable world context; it uses assert-mode world lookup. The switch maps the values listed above and defaults to the zero-initialized enum for any unhandled engine value.

## Related
* [Core Utilities](limen-core-system-core-utilities.md)
* [Quick Start](limen-core-quickstart-core-utilities.md)