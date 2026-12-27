# FThreadingStatics

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Threading/ThreadingStatics.h"` |
| **Inherits** | Plain C++ utility class |
| **Reflection** | Plain C++ |

## Purpose & Role

`FThreadingStatics` is an inline C++ helper for creating an Unreal runnable thread with a name, priority, and optional stack size. It returns ownership of the thread object in a unique pointer. It does not provide synchronization or join/wait behavior.

## Properties

No properties; the class exposes a static helper only.

## Functions

### `MakeRunnableThread`
```cpp
static TUniquePtr<FRunnableThread> MakeRunnableThread(const TSharedRef<FRunnable>& InRunnable,
    const TCHAR* ThreadName, EThreadPriority Priority = TPri_Normal, uint32 InStackSize = 0);
```
* **Specifiers:** C++ static inline method.
* **Parameters:** `InRunnable` is the shared runnable; `ThreadName` labels the thread; `Priority` defaults to normal; zero stack size uses platform default.
* **Returns:** `TUniquePtr<FRunnableThread>` owning the result of `FRunnableThread::Create`; can be empty if creation fails.
* **Behavior:** Gets a raw runnable pointer from the shared reference, creates the thread, and wraps the returned pointer.

## Lifecycle & Usage Notes

The caller owns the returned thread and should use Unreal's thread lifecycle API before releasing it. The runnable and any captured data must remain valid and be synchronized across threads.

## Related
* [Threading](limen-core-system-threading.md)
* [Quick Start](limen-core-quickstart-threading.md)
* [`FThreadedFunction`](limen-core-api-fthreaded-function.md)