# ULimenThreadPoolSubsystem

| |
:--- | :--- |
**Module** | `LimenThreadPool` |
**Header** | `#include "Subsystems/LimenThreadPoolSubsystem.h"` |
**Inherits** | `UGameInstanceSubsystem` |
**Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenThreadPoolSubsystem` owns a fixed set of runnable worker threads for one game instance and distributes CPU work among them. It accepts three job forms: a one-shot `void()` callable, a resumable `bool(double)` callable, or a shared reference to a custom [`ISliceJob`](limen-thread-pool-api-islice-job.md). The latter two can be called repeatedly until they report completion.

The subsystem is created only when the platform reports more than one logical core, the developer setting `bUseSubsystem` is enabled, and the resolved worker count is positive. That setting is false by default, so `GetSubsystem<ULimenThreadPoolSubsystem>()` can return null. The subsystem itself is the entry point for submitting work; `FLimenThreadPoolModule` does not own its workers.

## Functions

### `ULimenThreadPoolSubsystem`

```cpp
ULimenThreadPoolSubsystem();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** A subsystem instance with its internal worker count initialized to zero.
* **Behavior:** Does not create worker threads. Worker creation happens in `Initialize()` after eligibility checks.

### `ShouldCreateSubsystem`

```cpp
virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
```
* **Specifiers:** C++ only.
* **Parameters:** `Outer` — the outer object supplied by Unreal's subsystem framework.
* **Returns:** `false` if the base class disallows creation, there is at most one logical core, settings are absent or `bUseSubsystem` is false, or the configured thread count is not positive; otherwise `true`.
* **Behavior:** Queries the default `ULimenThreadPoolDeveloperSettings` and writes a `LogLimen` entry at `Log` verbosity for the core-count, disabled-setting, and non-positive-count rejection cases. It does not create threads.

### `Initialize`

```cpp
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
```
* **Specifiers:** C++ only.
* **Parameters:** `Collection` — the engine subsystem collection passed to the override and then to `Super::Initialize`.
* **Returns:** Nothing.
* **Behavior:** Reads the configured thread count, then compares it with `NumberOfCoresIncludingHyperthreads() - 1`. If the requested count exceeds that limit, it logs a warning and clamps to the limit (using one if the computed limit is not positive). It then creates the worker threads.

### `Deinitialize`

```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Stops each worker, waits for each worker thread to complete, clears the worker/thread map, logs teardown, then calls `Super::Deinitialize()`.

### `AddJob` — one-shot callable

```cpp
void AddJob(const TFunction<void()>& Job);
```
* **Specifiers:** C++ only.
* **Parameters:** `Job` — a callable that performs one unit of work and returns no completion status.
* **Returns:** Nothing.
* **Behavior:** Wraps the callable in an internal unsliced job and submits it through the shared-job overload, which asserts that submission occurs on the game thread. The worker checks that the stored callable is bound, invokes it once, and marks the job complete. An unbound callable triggers a `check` when the worker executes it. The callable runs on a worker thread, not on the game thread.

### `AddJob` — resumable callable

```cpp
void AddJob(const TFunction<bool(double)>& Job);
```
* **Specifiers:** C++ only.
* **Parameters:** `Job` — a callable receiving the slice budget in seconds; return `true` when all work is complete and `false` to be scheduled for another slice.
* **Returns:** Nothing.
* **Behavior:** Wraps the callback as an `ISliceJob` and submits it through the shared-job overload, which asserts that submission occurs on the game thread. The worker checks that the stored callback is bound before invoking it with its fixed slice budget (currently `1.0 / 16.0` seconds); callbacks returning `false` are appended to that worker's queue again. An unbound callback triggers a `check` when executed.

### `AddJob` — custom slice job

```cpp
void AddJob(const TSharedRef<ISliceJob>& Job);
```
* **Specifiers:** C++ only.
* **Parameters:** `Job` — a non-null shared reference to an implementation of `ISliceJob`.
* **Returns:** Nothing.
* **Behavior:** Asserts that submission occurs on the game thread, chooses the worker with the lowest reported job count, enqueues the job, wakes the worker, and logs the queue assignment. The worker's count includes the active job: it is incremented when queued and remains unchanged while a yielding job is re-enqueued, then decremented when that job completes or an active slice is discarded after stop is requested. Jobs still queued when the worker exits are not drained during shutdown. Custom jobs are responsible for honoring the budget and reporting completion.

### `CreateThreads`

```cpp
void CreateThreads();
```
* **Specifiers:** C++ only; protected.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Creates `ThreadCount` workers named `PoolThread_0`, `PoolThread_1`, and so on. It passes the configured per-thread stack size and priority to `FRunnableThread::Create`, stores each worker/thread pair, and logs the resulting map size. The subsystem calls this during initialization.

### `DestroyThreads`

```cpp
void DestroyThreads();
```
* **Specifiers:** C++ only; protected.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Requests all workers to stop, waits for all worker threads, clears the map, and logs completion. Shutdown is not a drain-all-queued-work operation: workers stop rather than continuing to service every queued job.

### `GetAvailableThread`

```cpp
TSharedRef<FPoolWorker, ESPMode::NotThreadSafe> GetAvailableThread() const;
```
* **Specifiers:** C++ only; protected.
* **Parameters:** None.
* **Returns:** A shared reference to the worker with the smallest reported queued-job count.
* **Behavior:** Asserts game-thread execution and that at least one worker exists, then scans the worker map and returns the first minimum-count worker. Equal counts are resolved by map iteration order.

## Lifecycle & Usage Notes

The default settings disable subsystem creation; enable `bUseSubsystem` and configure a positive thread count before relying on this API. Each `AddJob` overload ultimately requires an initialized pool with at least one worker. Submission is explicitly game-thread-only; job bodies execute on workers and must not assume game-thread access to `UObject` state. No completion delegate or automatic game-thread callback is provided.

```cpp
#include "Subsystems/LimenThreadPoolSubsystem.h"

void QueueCpuWork(ULimenThreadPoolSubsystem& ThreadPool)
{
    ThreadPool.AddJob([]()
    {
        // Perform thread-safe CPU work here.
    });
}
```

The worker releases its reference to a finished job by scheduling that release on the game thread. A resumable job may be invoked multiple times, and a long-running callback that does not yield can exceed the nominal slice budget.

## Related
* [ISliceJob API](limen-thread-pool-api-islice-job.md)
* [Developer Settings API](limen-thread-pool-api-ulimen-thread-pool-developer-settings.md)
* [Module Overview](limen-thread-pool-overview.md)