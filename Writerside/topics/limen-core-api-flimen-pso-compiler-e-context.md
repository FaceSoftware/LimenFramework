# FLimenPSOCompiler::EContext

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "PSO/LimenPSOCompiler.h"` |
| **Inherits** | `uint8` nested enum class |
| **Reflection** | Plain C++ enum |

## Purpose & Role

`FLimenPSOCompiler::EContext` selects the shader pipeline cache batching mode in [`FLimenPSOCompiler`](limen-core-api-flimen-pso-compiler.md). It distinguishes loading screens, UI, and active gameplay; it is not reflected to Blueprint.

## Values

| Value | Meaning |
| :--- | :--- |
| `LoadingScreen` | Uses fast batching mode. |
| `UI` | Uses background batching mode. |
| `InGame` | Pauses batching. |

## Lifecycle & Usage Notes

The context only supplies behavior when passed to `StartBatching`; it is not stored as a persistent property by the enum.

## Related
* [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
* [Quick Start](limen-core-quickstart-graphics-and-pso.md)
* [`FLimenPSOCompiler`](limen-core-api-flimen-pso-compiler.md)