# Job Scheduling

 | |
 :--- | :--- |
 **Module** | `LimenThreadPool` |
 **Entry Point** | `ULimenThreadPoolSubsystem` |
 **Dependencies** | Public: `Core`, `CoreUObject`, `DeveloperSettings`, `Engine`. Private: `LimenCore`, `Slate`, `SlateCore`, `AutomationTest`, plus `AutomationUtils` (`Game` targets) or `AutomationUtilsEditor` (`Editor` targets) |

## Overview & Problem Solved

Starting a thread for every short piece of background work is wasteful, and a long computation written as one call occupies its thread until it ends. This system keeps a fixed set of worker threads alive for the lifetime of the game instance and gives each of them its own job queue. A job either runs once, or runs in **slices**: it does a bounded amount of work, returns `false`, and is put back at the end of its worker's queue so that other jobs on that worker can run.

Use it when you want:

* Background C++ work on threads you control separately from the engine's, with a configurable count, stack size and priority.
* Cooperative time slicing, so that several long jobs on one worker make progress in turn.

Consider an alternative when:

* You need results, futures, dependencies, priorities per job or cancellation handles. The pool offers none of these; the engine task system (`UE::Tasks`, `Async`, `ParallelFor`) does.
* One long-lived or blocking job deserves a dedicated thread. See [Threading](limen-core-system-threading.md) in `LimenCore`.
* The work must touch `UObject`s or the world. Jobs run off the game thread.
* The pool cannot be relied on to exist: it is opt-in and is skipped on some machines and configurations.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenThreadPoolSubsystem`](limen-thread-pool-api-ulimen-thread-pool-subsystem.md) | `UGameInstanceSubsystem`. Creates, feeds and joins the workers. |
 [`ISliceJob`](limen-thread-pool-api-islice-job.md) | Public nested interface. `ExecuteSlice(BudgetSeconds)` returns `true` when the job is complete. |
 [`ISliceJob::FBudgetHelper`](limen-thread-pool-api-fbudget-helper.md) | Records a start time in cycles; `ShouldYield()` returns `true` once the budget has elapsed. |
 `FUnslicedJob` | Private adapter for `TFunction<void()>`. Calls it once and returns `true`. |
 `FDummySliceJob` | Private adapter for `TFunction<bool(double)>`. Forwards the budget and returns the callable's result. |
 `FPoolWorker` | Private `FRunnable`. One per thread, with a `TMpscQueue` of jobs, an auto-reset event and an atomic count of its waiting and running jobs. |
 [`ULimenThreadPoolDeveloperSettings`](limen-thread-pool-api-ulimen-thread-pool-developer-settings.md) | Configuration read when the subsystem is created and initialized. |
 [`EBP_ThreadPriority`](limen-thread-pool-api-ebp-thread-priority.md) | Priority setting, cast numerically to `EThreadPriority`. |

All three `AddJob` overloads end in the same path: the two callable overloads wrap the function in an adapter and pass it to the `ISliceJob` overload.

```text
Game thread                                   Worker thread (PoolThread_N)
-----------                                   ----------------------------
AddJob(...)
  pick worker with the fewest jobs
  ++count, enqueue, trigger event  ---------> dequeue
                                              ExecuteSlice(0.0625)
                                                false -> enqueue at the back, count unchanged
                                                true  -> --count, move job into a game-thread task
release the job reference  <-----------------
```

### Public interface

```cpp
void AddJob(const TFunction<void()>& Job);
void AddJob(const TFunction<bool(double)>& Job);
void AddJob(const TSharedRef<ISliceJob>& Job);
```

None of them returns a handle or a value. The callable overloads copy the `TFunction`, so reassigning your variable after submission does not change the queued work. The `ISliceJob` overload shares the object with the caller.

The subsystem also has protected `CreateThreads`, `DestroyThreads` and `GetAvailableThread` methods. None of them is virtual.

### Configuration

Settings are stored in the `Limen` config hierarchy (`UCLASS(Config="Limen")`) and shown under **Project Settings > Game > Limen - Thread Pool**.

Property | Type | Default | Effect |
:--- | :--- | :--- | :--- |
`bUseSubsystem` | `bool` | `false` | The subsystem is created only when `true`. |
`bAutoDetermineThreadCount` | `bool` | `true` | On Windows, requests one worker per physical core. |
`NumThreadsToUse` | `int32` | `0` | Requested worker count when automatic sizing is off. |
`MemoryPerThreadInBytes` | `int32` | `512` | Stack size passed to `FRunnableThread::Create`. |
`ThreadsPriority` | `EBP_ThreadPriority` | `Normal` | Priority of every worker. |

`EBP_ThreadPriority` values: `Normal` (0), `AboveNormal` (1), `BelowNormal` (2), `Highest` (3), `Lowest` (4), `SlightlyBelowNormal` (5), `TimeCritical` (6).

`GetThreadCount()` returns `NumThreadsToUse` when automatic sizing is off. Otherwise it returns `FWindowsPlatformMisc::NumberOfCores()` on Windows and `0` on every other platform.

<!-- TODO: verify that the 512-byte default stack size is intentional; the effective stack size of such a thread depends on how the platform rounds or replaces the request -->

## Lifecycle & Data Flow

### 1. Initialization

`ShouldCreateSubsystem` returns `false` if any of these checks fails, in this order. The last three write a message to `LogLimen` at `Log` verbosity.

1. The base class rejects creation.
2. The machine has one logical core or fewer.
3. `bUseSubsystem` is `false`.
4. `GetThreadCount()` is zero or negative.

`Initialize` then reads the thread count and clamps it to the number of logical cores minus one, logging a warning when it has to. `CreateThreads` creates each `FPoolWorker`, names it `PoolThread_0`, `PoolThread_1` and so on, starts it with the configured stack size and priority, and stores the worker and thread pair in a map.

On a CPU without simultaneous multithreading, the physical and logical core counts are equal. Automatic sizing therefore asks for one worker too many, is clamped, and warns at every start.

### 2. Submission

`AddJob(const TSharedRef<ISliceJob>&)`:

1. Asserts `IsInGameThread()`.
2. `GetAvailableThread` asserts that at least one worker exists, then picks the worker with the smallest job count, which includes the job it is running. Ties go to the first worker in the map, which is `PoolThread_0` when all are equal.
3. `QueueJob` increments the count, enqueues the job and triggers the worker's event.
4. Logs the chosen thread and its queue count to `LogLimen`.

A job stays on the worker it was given to. There is no work stealing or migration.

### 3. Execution

Each worker loops in `Run` until it is told to stop:

1. Dequeue the next job. If the queue is empty, wait on the event without a timeout.
2. Call `ExecuteSlice` with a budget of `1/16` second (62.5 ms). The budget is a constant and cannot be configured.
3. If it returned `false` and the worker is not stopping, enqueue the job again at the back of the same queue. The job count does not change.
4. Otherwise, the job is complete or the worker is stopping: decrement the job count and move the job reference into a game-thread task that releases it.

Because the count is decremented only when a job leaves the worker, it includes the job that is currently executing.

The budget is advisory. The worker cannot interrupt a slice; the job must check the time and return by itself.

The source comment next to the budget says "16 frame times", while the value is one sixteenth of a second. <!-- TODO: verify which slice budget is intended -->

Because the finished job is released on the game thread, a job object, and everything a lambda job captured, is destroyed on the game thread when the pool holds the last reference. This happens when the game thread next processes its task queue, not at the instant the job returns.

In builds other than Shipping and Test, each release is followed by a second game-thread task that logs the thread name and remaining job count. The message says `completed job`, or `discarded unfinished job on stop` when the job returned `false` while the worker was stopping.

### 4. Completion

The pool has no completion delegate or future. A job that must report back has to do it itself, typically with `AsyncTask(ENamedThreads::GameThread, ...)`. Such a callback is queued independently of the pool and can run after the pool has been destroyed.

### 5. Teardown

`Deinitialize` calls `DestroyThreads`, which:

1. Calls `Stop` on every worker, setting the stop flag and triggering the event. All workers are signalled before any of them is joined.
2. Waits for each thread to finish. A slice that is already running completes first.
3. Empties the map, destroying the threads, workers and their queues.

Jobs still waiting in a queue when their worker sees the stop flag are **never executed**. Their references, including lambda captures, are released during teardown. A running sliced job that returns `false` is not called again, and its reference is released by a game-thread task, so only when the game thread next processes its task queue. No callback reports either case.

## Decoupling & Extension Points

* **`ISliceJob`** is the extension point. Derive from it to keep state between slices, expose progress or a cancel flag, or clean up in a destructor. The pool depends only on `ExecuteSlice`.
* **Callables** cover simple cases without declaring a type.
* **`FBudgetHelper`** can be used in both `ISliceJob` implementations and `TFunction<bool(double)>` jobs.
* **Developer settings** change the pool size and priority without code changes. They are read when a game instance starts, so restart the Play In Editor session after editing them.

The subsystem has no virtual scheduling hooks, and the workers are private. Changing the worker selection or the slice budget requires editing the module. Deriving from `ULimenThreadPoolSubsystem` does not replace it: Unreal creates a subsystem for each concrete subsystem class, so you would get an additional pool.

## Limitations & Edge Cases

<warning>
Load balancing compares the number of jobs, not their cost. An idle worker is preferred over a busy one, but a worker running one long job is preferred over a worker holding two short ones, and ties go to the first worker in the map whatever it is running. The new job stays there although another worker may become free first.
</warning>

Because of the tie-break rule, short jobs that each finish before the next one is submitted all land on `PoolThread_0`.

* **Game thread only:** calling `AddJob` elsewhere asserts. A running job cannot submit follow-up work directly; it must dispatch to the game thread first. The guard is a `check`, so builds that compile checks out (Shipping by default) do not catch the mistake.
* **After teardown:** `AddJob` on a subsystem with no workers asserts.
* **Shutdown blocks:** the game thread waits for every running slice. An unsliced job that loops forever hangs shutdown.
* **Deadlock risk:** a job that waits for the game thread while the game thread is waiting in `DestroyThreads` never finishes.
* **No ordering guarantee:** jobs on different workers run concurrently. Within one worker the queue is first in, first out, but a sliced job moves to the back after each slice.
* **Spinning:** a job that returns `false` while waiting for something is re-run immediately if nothing else is queued, using a full core.
* **Same instance twice:** nothing prevents submitting one job object again while it is still queued or running. It can then execute on two workers at once.
* **Empty functions:** an empty `TFunction` is accepted by `AddJob` and asserts later on the worker.
* **Garbage collection:** references held by jobs are invisible to the collector. Capture `TWeakObjectPtr` and dereference it on the game thread.
* **Platforms:** the settings are described as Windows only. In code, only automatic sizing is Windows specific; other platforms can set `bAutoDetermineThreadCount` to `false` and a positive `NumThreadsToUse`.
* **Multiple game instances:** each game instance, including each Play In Editor client in one process, creates its own set of workers.
* **Thread creation failure:** the result of `FRunnableThread::Create` is stored in a `TSharedRef` without a check, so a null result asserts.
* **Log volume:** every submission writes to `LogLimen`, which adds up when many small jobs are queued.

## Related

* [Quick Start: Job Scheduling](limen-thread-pool-quickstart-job-scheduling.md)
* [Module Overview](limen-thread-pool-overview.md)
