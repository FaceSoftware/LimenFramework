# ISliceJob

| |
:--- | :--- |
**Module** | `LimenThreadPool` |
**Header** | `#include "Subsystems/LimenThreadPoolSubsystem.h"` |
**Inherits** | None |
**Reflection** | Plain C++ nested struct (`ULimenThreadPoolSubsystem::ISliceJob`) |

## Purpose & Role

`ULimenThreadPoolSubsystem::ISliceJob` is the C++ contract for work that the pool may execute in multiple bounded slices. Implement it when a job needs to preserve its own progress between calls or control exactly when it yields. The pool holds a shared reference, invokes `ExecuteSlice()` on a worker, and considers the job complete only when that method returns `true`.

The interface is nested in the subsystem and is not an Unreal `UINTERFACE`; it has no reflection, Blueprint dispatch, cancellation hook, or completion event. For simpler tasks, use either `AddJob(const TFunction<void()>&)` for work completed in one call or the `bool(double)` callback overload for a resumable callable.

## Functions

### `~ISliceJob`

```cpp
virtual ~ISliceJob() = default;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Provides a virtual destructor so derived job implementations can be destroyed safely through the interface pointer when their shared ownership ends.

### `ExecuteSlice`

```cpp
virtual bool ExecuteSlice(double BudgetSeconds) = 0;
```
* **Specifiers:** C++ only; pure virtual.
* **Parameters:** `BudgetSeconds` — the maximum slice duration passed by the worker, currently `1.0 / 16.0` seconds. It is guidance for cooperative yielding, not preemption.
* **Returns:** `true` when the entire job is complete; `false` when it has remaining work and should be queued for another slice.
* **Behavior:** The worker calls this method outside the game thread. If the result is `false` and the worker is not stopping, it re-enqueues the same job. The implementation must store progress between calls and perform any required thread synchronization itself.

## Lifecycle & Usage Notes

Create an implementation with shared ownership and submit it through `ULimenThreadPoolSubsystem::AddJob(const TSharedRef<ISliceJob>&)`. Implementations must not assume that `ExecuteSlice()` runs on the game thread, and returning `false` can lead to another invocation later. The pool does not forcibly interrupt a slice that runs past its budget.

## Related
* [Thread-Pool Subsystem API](limen-thread-pool-api-ulimen-thread-pool-subsystem.md)
* [Slice Budget Helper API](limen-thread-pool-api-fbudget-helper.md)
* [Module Overview](limen-thread-pool-overview.md)