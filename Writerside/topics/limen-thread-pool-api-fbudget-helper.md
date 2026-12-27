# FBudgetHelper

| |
:--- | :--- |
**Module** | `LimenThreadPool` |
**Header** | `#include "Subsystems/LimenThreadPoolSubsystem.h"` |
**Inherits** | None |
**Reflection** | Plain C++ nested struct (`ULimenThreadPoolSubsystem::ISliceJob::FBudgetHelper`) |

## Purpose & Role

`FBudgetHelper` is a small per-slice timer available inside the nested `ISliceJob` interface. Construct it with a duration in seconds, then poll `ShouldYield()` while processing a slice to decide when to return `false` from `ExecuteSlice()` and let the pool reschedule the remaining work.

It measures elapsed platform cycles from the helper's construction time; it does not interrupt work, enforce a hard deadline, or reschedule a job itself. The owning job determines how to preserve progress and respond to the result.

## Functions

### `FBudgetHelper`

```cpp
explicit FBudgetHelper(const double BudgetSeconds);
```
* **Specifiers:** C++ only; explicit constructor.
* **Parameters:** `BudgetSeconds` — requested duration in seconds. The helper does not validate or clamp the input; callers should supply a non-negative duration appropriate for one slice.
* **Returns:** A helper whose timer begins at construction.
* **Behavior:** Captures `FPlatformTime::Cycles64()` and converts the requested duration to platform cycles using `FPlatformTime::SecondsToCycles64()`.

### `ShouldYield`

```cpp
bool ShouldYield() const;
```
* **Specifiers:** C++ only; `const`.
* **Parameters:** None.
* **Returns:** `true` once the cycle count elapsed since construction is greater than or equal to the converted budget; otherwise `false`.
* **Behavior:** Reads the current cycle count and compares elapsed cycles with the stored budget. It does not reset or extend the timer, so construct a new helper for each independently budgeted slice.

## Lifecycle & Usage Notes

Keep the helper local to the slice it measures and use it cooperatively from the job's worker-thread execution. For example, an `ISliceJob` implementation can check `ShouldYield()` inside its work loop and return `false` when the helper reports elapsed time. The helper itself has no public data members or delegate events.

## Related
* [ISliceJob API](limen-thread-pool-api-islice-job.md)
* [Thread-Pool Subsystem API](limen-thread-pool-api-ulimen-thread-pool-subsystem.md)
* [Module Overview](limen-thread-pool-overview.md)