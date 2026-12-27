# FThreadedFunction

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Threading/ThreadedFunction.h"` |
| **Inherits** | `FRunnable` |
| **Reflection** | Plain C++ final class |

## Purpose & Role

`FThreadedFunction` wraps a no-argument callable as an Unreal `FRunnable`, allowing it to be owned by an `FRunnableThread`. A second optional callback runs when `Stop()` is called. It does not create its own thread; use [`FThreadingStatics`](limen-core-api-fthreading-statics.md) or Unreal thread APIs to execute it.

## Properties

Stored work and stop callbacks are private `TFunction<void()>` values; there are no public/protected properties.

## Functions

### `FThreadedFunction`
```cpp
explicit FThreadedFunction(const TFunction<void()>& InFunction,
    const TFunction<void()>& InStopCallback = [] {});
```
* **Specifiers:** Explicit C++ constructor.
* **Parameters:** `InFunction` is invoked by `Run`; optional `InStopCallback` is invoked by `Stop` and defaults to no-op.
* **Returns:** None.
* **Behavior:** Copies both functions into private storage; it does not validate an empty work function.

### `Run`
```cpp
virtual uint32 Run() override;
```
* **Specifiers:** `FRunnable` override.
* **Parameters:** None.
* **Returns:** `LimenThreading::ExitCodes::Success` after the work function returns.
* **Behavior:** Calls the stored function synchronously on the thread executing the runnable. Exceptions/cancellation are not handled here.

### `Stop`
```cpp
virtual void Stop() override;
```
* **Specifiers:** `FRunnable` override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the stored stop callback; it does not itself signal or wait for a thread beyond this callback.

## Lifecycle & Usage Notes

`FRunnableThread` controls the lifetime and calling thread. `Stop()` may run on a different thread from `Run`; callbacks must synchronize shared state themselves. The wrapper provides no cancellation flag or join operation.

## Related
* [Threading](limen-core-system-threading.md)
* [Quick Start](limen-core-quickstart-threading.md)
* [`FThreadingStatics`](limen-core-api-fthreading-statics.md)