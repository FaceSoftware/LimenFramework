# LimenThreadPool

| |
:--- | :--- |
**Plugin** | `LimenCore` (Limen Core 1.0, beta, engine association 5.3) |
**Module** | `LimenThreadPool` |
**Type** | `Runtime` |
**Loading Phase** | `Default` |

## Overview

`LimenThreadPool` runs C++ work on a fixed set of worker threads owned by the game instance. It contributes:

* A `UGameInstanceSubsystem`, `ULimenThreadPoolSubsystem`, that creates the workers and accepts one-shot jobs, resumable callables and custom job objects.
* A job interface, `ULimenThreadPoolSubsystem::ISliceJob`, for work that yields and resumes, with a small time-budget helper.
* A developer settings class, `ULimenThreadPoolDeveloperSettings`, shown under **Project Settings > Game > Limen - Thread Pool**, that enables the pool and sets worker count, stack size and priority.

<warning>
The pool is <b>disabled by default</b>. Until <code>bUseSubsystem</code> is enabled, <code>GetSubsystem&lt;ULimenThreadPoolSubsystem&gt;()</code> returns <code>nullptr</code>.
</warning>

The API is C++ only. The module has no Blueprint functions, delegates, Gameplay Tags or replication.

The module class, `FLimenThreadPoolModule`, has empty `StartupModule()` and `ShutdownModule()` implementations.

## Dependencies

From `LimenThreadPool.Build.cs`:

Visibility | Modules |
:--- | :--- |
Public | `Core`, `CoreUObject`, `DeveloperSettings`, `Engine` |
Private | `Slate`, `SlateCore`, `AutomationTest`, `LimenCore` |
Private, `Game` targets only | `AutomationUtils` |
Private, `Editor` targets only | `AutomationUtilsEditor` |

The public dependencies cover the types exposed by the public headers, such as `UGameInstanceSubsystem` and `UDeveloperSettings`. `LimenCore` is used internally, mainly for logging (`LogLimen`, `LIMEN_LOG`). None of the module's source files include `Slate` or `SlateCore` headers.

## Systems

System | Purpose | Guides |
:--- | :--- | :--- |
Job Scheduling | Creates the worker threads, distributes jobs, resumes sliced jobs and shuts the pool down. | [Architecture](limen-thread-pool-system-job-scheduling.md), [Quick Start](limen-thread-pool-quickstart-job-scheduling.md) |

## API Reference

Type | Header | Role |
:--- | :--- | :--- |
[`FLimenThreadPoolModule`](limen-thread-pool-api-flimen-thread-pool-module.md) | `LimenThreadPool.h` | Module entry point. Not exported. |
[`ULimenThreadPoolSubsystem`](limen-thread-pool-api-ulimen-thread-pool-subsystem.md) | `Subsystems/LimenThreadPoolSubsystem.h` | Owns the workers and accepts jobs. |
[`ULimenThreadPoolSubsystem::ISliceJob`](limen-thread-pool-api-islice-job.md) | `Subsystems/LimenThreadPoolSubsystem.h` | Interface for custom and resumable jobs. |
[`ULimenThreadPoolSubsystem::ISliceJob::FBudgetHelper`](limen-thread-pool-api-fbudget-helper.md) | `Subsystems/LimenThreadPoolSubsystem.h` | Reports when a slice budget has elapsed. |
[`ULimenThreadPoolDeveloperSettings`](limen-thread-pool-api-ulimen-thread-pool-developer-settings.md) | `Developer/LimenThreadPoolDeveloperSettings.h` | Project configuration of the pool. |
[`EBP_ThreadPriority`](limen-thread-pool-api-ebp-thread-priority.md) | `Developer/LimenThreadPoolDeveloperSettings.h` | Worker thread priority. |

## Automation Tests

The module ships its tests in `Private/AutomationTests/`. They create workers directly, so they do not depend on `bUseSubsystem`.

Test name | Covers |
:--- | :--- |
`Limen.Core.ThreadPool.PrimeWorkload` | Primality checks written as `ISliceJob` run to completion with correct results. |
`Limen.Core.ThreadPool.Boundary` | Function ownership, job release thread, concurrent submission and reslicing, multiple workers, selection of an idle worker over a busy one, teardown and recreation. |
`LimenPerformance.Core.ThreadPool.ThroughputAndQueueLatency` | Throughput and queue latency across worker, job and workload sizes. |
`LimenStress.Core.ThreadPool.RepeatedWorkersWithQueuedWork` | Repeated teardown with queued work. |

The `Boundary`, performance and stress tests are compiled only when `WITH_DEV_AUTOMATION_TESTS` is set. The `PrimeWorkload` spec file has no such guard.
