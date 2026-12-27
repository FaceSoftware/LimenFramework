# Threading

 | |
 :--- | :--- |
 **Module** | `LimenCore` |
 **Entry Point** | `FThreadingStatics` |
 **Dependencies** | `LimenCore`, `Core` |

## Overview & Problem Solved

Running a piece of work on a dedicated thread in Unreal normally means writing an `FRunnable` subclass, creating an `FRunnableThread` and guarding shared data. This system provides a small version of each step:

* `FThreadedFunction` turns a lambda into an `FRunnable`.
* `FThreadingStatics::MakeRunnableThread` creates the thread and returns it in a `TUniquePtr`.
* `TAtomicArray` is a lock-guarded array for passing values between threads.

Use it for a long-lived or blocking job that deserves its own thread. For many short jobs prefer the engine task system (`UE::Tasks`, `Async`, `ParallelFor`), which reuses worker threads.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 `FThreadedFunction` | `final` `FRunnable` storing a work function and an optional stop callback. Exported. |
 `FThreadingStatics` | One inline static factory. Not marked `LIMENCORE_API`, but usable from other modules because it is inline. |
 `TAtomicArray` | Header-only template that inherits `TArray` with `protected` access and locks an `FCriticalSection`. |
 `LimenThreading::ExitCodes` | Exit code constants in `Namespaces/GlobalInfo.h`; `FThreadedFunction::Run` returns `Success` (0). |

The three main types are independent: the factory accepts any `FRunnable`, and the array works with any threading mechanism.

### `FThreadedFunction`

 Member | Behavior |
 :--- | :--- |
 `explicit FThreadedFunction(const TFunction<void()>& InFunction, const TFunction<void()>& InStopCallback = [] {})` | Copies both functions. |
 `Run()` | Calls the work function once, then returns `LimenThreading::ExitCodes::Success`. |
 `Stop()` | Calls the stop callback. It does not interrupt the work function. |

### `FThreadingStatics`

```cpp
static TUniquePtr<FRunnableThread> MakeRunnableThread(
    const TSharedRef<FRunnable>& InRunnable,
    const TCHAR* ThreadName,
    EThreadPriority Priority = TPri_Normal,
    uint32 InStackSize = 0);
```

It passes the raw runnable pointer to `FRunnableThread::Create` and wraps the result. A stack size of `0` means the platform default. The returned pointer is null if the engine could not create the thread.

### `TAtomicArray`

 Member | Behavior |
 :--- | :--- |
 `int32 Insert(const T&)` / `int32 Insert(T&&)` | Appends under the lock and returns the index at that moment. |
 `T PopAt(int32 Index)` | Copies the element, removes it without shrinking, returns the copy. |
 `void RemoveInvalid()` | Only calls `Shrink()`. Removes nothing, despite the name. |
 `TArray<T> Copy() const` | Returns a snapshot taken under the lock. |
 `ArrayLock` | `protected mutable FCriticalSection`. |

There is no `Num`, `IsEmpty`, iteration or indexed access.

## Lifecycle & Data Flow

1. **Initialization:** Build the runnable with `MakeShared`, then pass it to `MakeRunnableThread`. The thread starts immediately; `Run` can execute before the factory returns to you.
2. **Runtime Execution:** The new thread calls `Run`, which calls your function. Results go back through thread-safe containers or `std::atomic` / `FThreadSafeBool` flags. Use `FRunnableThread::WaitForCompletion()` to join.
3. **Teardown:** Destroying the `TUniquePtr` destroys the `FRunnableThread`. The engine's platform thread destructor kills a still-owned thread with waiting, which calls `FRunnable::Stop` and then blocks until `Run` returns. Only after that may the runnable and captured data be destroyed.

## Decoupling & Extension Points

* Implement your own `FRunnable` (with `Init` and `Exit`) and use it with the same factory when `FThreadedFunction`, which is `final`, is not enough.
* The stop callback is the hook for cooperative cancellation: set a flag or trigger an event that your work function observes.
* Derive from `TAtomicArray` to add atomic compound operations such as a try-pop. The base array and `ArrayLock` are accessible to subclasses; always take the lock.

## Limitations & Edge Cases

<warning>
The created thread does not keep the runnable alive. Passing a temporary such as <code>MakeShared&lt;FThreadedFunction&gt;(...)</code> directly to <code>MakeRunnableThread</code> leaves the thread using a destroyed object.
</warning>

* **Lifetime order:** store the shared runnable next to the thread pointer and declare the thread **after** it (and after all captured state), so the thread is destroyed first.
* **Blocking destruction:** releasing the thread waits for the work to finish. A loop that never checks a stop flag hangs the caller.
* **Captured objects:** raw `this` or `UObject` pointers in the lambda are not tracked. Most `UObject` and world APIs are game-thread only.
* **Empty work function:** `Run` and `Stop` call the stored functions without checking them.
* **Header dependencies:** `ThreadingStatics.h` includes only `CoreMinimal.h`. Include `HAL/Runnable.h` and `HAL/RunnableThread.h` before it.
* **`TAtomicArray::PopAt`** asserts on an invalid index, including on an empty array. Because there is no locked size query, `Copy().Num()` followed by `PopAt` is only safe when a single thread removes elements. It also copies the whole array.
* **Indices are not stable:** the index returned by `Insert` shifts when earlier elements are removed.
* **Element type:** `PopAt` and `Copy` need a copyable `T`. `UObject` pointers stored in it are not visible to the garbage collector.
* **Not atomic in the `std::atomic` sense:** it is a locked container. Each call is safe on its own; sequences of calls are not.
* **Not copyable:** it owns a critical section.
* **Replication:** none of these types replicate or are exposed to Blueprint.

## Related

* [Quick Start: Threading](limen-core-quickstart-threading.md)
* [Module Overview](limen-core-module-overview.md)
