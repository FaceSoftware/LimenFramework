# FLimenPSOCompiler

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "PSO/LimenPSOCompiler.h"` |
| **Inherits** | Plain C++ class |
| **Reflection** | Plain C++ singleton |

## Purpose & Role

`FLimenPSOCompiler` is a process-wide singleton wrapper around `FShaderPipelineCache` batching. It switches batching between fast mode for loading screens, background mode for UI, and paused while in-game. It controls the cache's batching state only; it does not compile shaders itself.

## Properties

No public/protected properties. Construction is private; the singleton instance is function-local static storage.

## Functions

### `Get`
```cpp
static FLimenPSOCompiler* Get();
```
* **Specifiers:** C++ static.
* **Parameters:** None.
* **Returns:** Pointer to the singleton instance.
* **Behavior:** Creates the static instance on first call and returns its address.

### `~FLimenPSOCompiler`
```cpp
~FLimenPSOCompiler();
```
* **Specifiers:** C++ destructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty; singleton destruction occurs during static teardown.

### `StartBatching`
```cpp
void StartBatching(EContext InContext);
```
* **Specifiers:** C++ only.
* **Parameters:** `LoadingScreen`, `UI`, or `InGame` context.
* **Returns:** None.
* **Behavior:** `InGame` pauses batching and returns. Other contexts pause, set `Fast` for loading screens or `Background` for UI, then resume batching.

### `StopBatching`
```cpp
void StopBatching();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Pauses shader pipeline cache batching.

### `IsBatchingRunning`
```cpp
bool IsBatchingRunning();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Logical negation of `FShaderPipelineCache::IsBatchingPaused()`.
* **Behavior:** Reads current engine batching status.

## Lifecycle & Usage Notes

The singleton has no explicit per-world ownership and shares engine cache state across contexts. `StartBatching(InGame)` is equivalent to pausing; it does not remember the previous context. Use [`EContext`](limen-core-api-flimen-pso-compiler-e-context.md) values from the same header.

## Related
* [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
* [Quick Start](limen-core-quickstart-graphics-and-pso.md)
* [`EContext`](limen-core-api-flimen-pso-compiler-e-context.md)