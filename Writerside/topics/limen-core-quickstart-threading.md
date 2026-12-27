# Threading

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCore"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenCore" });
  ```
  The example also needs `Core`.

## Minimal C++ Integration

### 1. Include the Required Headers

The engine headers come first because `ThreadingStatics.h` does not include them itself.

```cpp
#include "HAL/CriticalSection.h"
#include "HAL/Runnable.h"
#include "HAL/RunnableThread.h"
#include "Misc/ScopeLock.h"

#include "Threading/ThreadedFunction.h"
#include "Threading/ThreadingStatics.h"
#include "Utils/TAtomicArray.h"

#include <atomic>
```

### 2. Core Usage

A worker that produces values on its own thread, with cooperative cancellation and a safe shutdown order. The small subclass adds a try-pop, which `TAtomicArray` does not provide.

```cpp
struct FResultQueue : public TAtomicArray<int32>
{
    bool TryPopFront(int32& OutValue)
    {
        FScopeLock Lock(&ArrayLock);
        if (TArray<int32>::Num() == 0)
        {
            return false;
        }
        OutValue = TArray<int32>::operator[](0);
        TArray<int32>::RemoveAt(0, 1, EAllowShrinking::No);
        return true;
    }
};

class FSquaresWorker
{
public:
    ~FSquaresWorker()
    {
        Cancel();
    }

    void Start()
    {
        if (Thread)
        {
            return;
        }

        bStopRequested = false;
        Runnable = MakeShared<FThreadedFunction>(
            [this]
            {
                for (int32 Index = 0; Index < 100 && !bStopRequested; ++Index)
                {
                    Results.Insert(Index * Index);
                }
            },
            [this]
            {
                bStopRequested = true;
            });

        Thread = FThreadingStatics::MakeRunnableThread(
            Runnable.ToSharedRef(), TEXT("SquaresWorker"), TPri_BelowNormal);
    }

    /** Blocks until the work has finished. */
    void Wait()
    {
        if (Thread)
        {
            Thread->WaitForCompletion();
        }
    }

    /** Requests a stop, blocks until the thread exits and releases it. */
    void Cancel()
    {
        Thread.Reset();
        Runnable.Reset();
    }

    bool TryGetResult(int32& OutValue)
    {
        return Results.TryPopFront(OutValue);
    }

private:
    FResultQueue Results;
    std::atomic<bool> bStopRequested{false};
    TSharedPtr<FRunnable> Runnable;
    // Declared last so that it is destroyed first.
    TUniquePtr<FRunnableThread> Thread;
};

void RunSquaresExample()
{
    FSquaresWorker Worker;
    Worker.Start();
    Worker.Wait(); // For demonstration only; do not block the game thread on long work.

    int32 Count = 0;
    int32 Value = 0;
    while (Worker.TryGetResult(Value))
    {
        ++Count;
    }
    UE_LOG(LogTemp, Log, TEXT("Worker produced %d results"), Count);
}
```

In gameplay code, keep the worker as a member, call `TryGetResult` from a tick or timer, and let the destructor or `Cancel` shut it down.

## Verification

* `RunSquaresExample()` logs `Worker produced 100 results`.
* A thread named `SquaresWorker` is visible in the debugger while the work runs.
* The automation test `Limen.Core.AtomicArray.ConcurrentInsertAndSnapshot` exercises concurrent inserts, snapshots and removals on `TAtomicArray`.

## Common Pitfalls

* **Temporary runnable:** the thread stores only a raw pointer. Keep the shared pointer alive.
* **Wrong member order:** if the runnable or captured data is destroyed before the thread, the thread reads freed memory.
* **Ignoring the stop flag:** destroying the thread waits for `Run` to return.
* **Popping blindly:** `PopAt` asserts on an empty array.
* **Expecting `RemoveInvalid` to filter:** it only releases unused capacity.
* **Touching `UObject`s from the worker:** marshal back to the game thread, for example with `AsyncTask(ENamedThreads::GameThread, ...)`.

## Next Steps

* [Architecture: Threading](limen-core-system-threading.md)
