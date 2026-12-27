# Random Stream

 | |
 :--- | :--- |
 **Module** | `LimenGlobalRandomStream` |
 **Entry Point** | `ULimenGlobalRandomStreamSubsystem` |
 **Dependencies** | `Core`, `CoreUObject`, `Engine`, `NavigationSystem` (used by the navigation point helper) |

## Overview & Problem Solved

Calls to `FMath::Rand` and `FMath::FRand` do not go through a stream that your game owns, which makes a random run hard to reproduce. This system keeps one `FRandomStream` for the whole engine process. Seed it, make the same calls in the same order, and you get the same results.

Use it when:

- You want one seed to drive several gameplay features, for example loot, shuffles, and chance gates.
- You need the same helpers in C++ and Blueprint.
- You need a batch of random integers, optionally unique or filtered by a predicate.

Use your own `FRandomStream` instead when:

- One feature must be reproducible regardless of what other code draws. Every consumer of this subsystem advances the same sequence.
- You need a separate sequence per world, player, or Play-In-Editor (PIE) instance.
- You need high-volume draws from worker threads. Every draw takes the same lock.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenGlobalRandomStreamSubsystem`](limen-global-random-stream-api-ulimen-global-random-stream-subsystem.md) | `UEngineSubsystem` that owns the stream, seeds it, and performs draws under a critical section. |
 [`ULimenGlobalRandomStreamUtils`](limen-global-random-stream-api-ulimen-global-random-stream-utils.md) | Static helpers built on the subsystem: `RandomPercentage`, `ShuffleArray`, and `GetRandomReachablePointInCircumference`. |
 `FRandomStreamRef`, `FRandomStreamPtr` | Shared reference and pointer aliases for `FRandomStream`, both in `ESPMode::NotThreadSafe`. |

The subsystem holds two private members: `GlobalRandomStream` (an `FRandomStreamPtr`) and `RandomStreamSection` (an `FCriticalSection`). A private nested template, `TRange`, sorts a pair of bounds into `Min` and `Max`. This is why every bounded method accepts its bounds in either order.

The library holds no state. It always goes through `ULimenGlobalRandomStreamSubsystem::Get()`.

### Subsystem Operations

 Method | Blueprint | Result |
 :--- | :--- | :--- |
 `SetSeed(Seed)` | Callable | Restarts the sequence from `Seed`. |
 `SetSeedWithCurrentTime()` | Callable | Restarts the sequence from a time-derived seed. |
 `WithLockedStream(Callback)` | No | Runs the callback with the stream while the lock is held. |
 `GetGlobalRandomStream()` | No | **Deprecated.** Shared reference to the stream itself, usable outside the lock. |
 `RandomFloat()` | No | Value in `[0, 1)`. |
 `GetFraction()` | Pure | Value in `[0, 1)`. Gives the same result as `RandomFloat()`. |
 `RandomIntRange(Start, End)` | Pure | Integer in the range, both ends included. |
 `RandomIntRange<T>(Start, End)` | No | The same draw, converted with `static_cast<T>`. |
 `RandomFloatRange(Start, End)` | Pure | Float between the bounds. |
 `GenerateRandomUniqueNumbers(Start, End, Count)` | Callable | Up to `Count` distinct integers. |
 `GenerateRandomNumbers(Start, End, Count)` | Callable | `Count` integers, repeats allowed. |
 `GenerateValidRandomUniqueNumbers(Start, End, Count, IsNumberValid)` | No | Up to `Count` distinct integers that pass the predicate. |
 `GenerateValidRandomNumbers(Start, End, Count, IsNumberValid)` | No | Up to `Count` integers that pass the predicate, repeats allowed. |

`Get()` returns `GEngine->GetEngineSubsystem<ULimenGlobalRandomStreamSubsystem>()`. It does not check `GEngine` for null.

### Library Operations

 Function | Blueprint | Behavior |
 :--- | :--- | :--- |
 `RandomPercentage(ChanceToWin, bWon)` | Callable, with exec pins for the result | Rolls against a percentage from 0 to 100. |
 `ShuffleArray(In)` | No (C++ template) | Returns a shuffled copy and leaves the input unchanged. |
 `GetRandomReachablePointInCircumference(Caller, Origin, Radius, NumOfPoints, OutLocation, bSuccess)` | Callable | Samples points on a circle and picks one that has a complete navigation path from the origin. |

## Lifecycle & Data Flow

### 1. Initialization

The engine creates the subsystem and calls `Initialize()`, which picks a seed and then allocates the stream under the lock:

 Build | Initial seed |
 :--- | :--- |
 `WITH_EDITOR` | Always `0`. |
 Otherwise | `FDateTime::UtcNow().ToUnixTimestamp() ^ FPlatformTime::Cycles()`, narrowed to `int32`. |

`WITH_EDITOR` is a compile-time switch, so every process built as an editor target starts at seed `0`.

Because this is an engine subsystem, `Initialize()` runs once per process, not once per world or PIE session. In the editor, the second PIE session continues the sequence where the first one stopped. Call `SetSeed` at the start of a run if you need each run to repeat.

### 2. Seeding

- `SetSeed(Seed)` locks, then calls `FRandomStream::Initialize(Seed)`.
- `SetSeedWithCurrentTime()` locks, then calls `FRandomStream::Initialize(NAME_None)`. The engine treats `NAME_None` as a request to seed from the platform cycle counter. It is not a calendar timestamp.

### 3. Single Draws

Each of these locks the critical section, advances the stream once, and returns:

- `RandomFloat()` calls `FRand()`.
- `GetFraction()` calls `GetFraction()` on the stream.
- `RandomIntRange()` sorts the bounds and calls `RandRange(Min, Max)`.
- `RandomFloatRange()` sorts the bounds and calls `FRandRange(Min, Max)`.

`WithLockedStream(Callback)` takes the same lock, passes the stream to the callback by reference, and releases the lock when the callback returns. Use it for `FRandomStream` operations that the subsystem does not wrap, or to make several draws that no other locked caller can interleave. The stream reference must not be stored or used after the call.

### 4. Unique Batches

`GenerateValidRandomUniqueNumbers` performs a sparse Fisher–Yates shuffle, so it never allocates the whole range:

1. Sorts the bounds. If `Count <= 0`, returns an empty array without drawing.
2. Computes the number of candidates, `Max - Min + 1`, in `int64`. The target is the smaller of `Count` and that number.
3. Limits the attempts to `min(candidates, max(1024, target * 64))`.
4. For each attempt, locks only long enough to draw one `GetUnsignedInt()`, then maps it to a slot among the remaining candidates.
5. Uses a `TMap` of swaps to read the candidate in that slot and remove it from the pool, so no value is visited twice.
6. Calls `IsNumberValid` outside the lock and appends the value if it passes.

The default predicate accepts everything, so `GenerateRandomUniqueNumbers` always returns `min(Count, range size)` values, in random order.

With a restrictive predicate the result can be shorter than requested, or empty. On a range larger than the attempt limit, this can happen even though valid values exist.

### 5. Repeated Batches

`GenerateValidRandomNumbers` returns an empty array if `Count <= 0`. Otherwise it reserves `Count` elements and calls `GenerateValidRandomUniqueNumbers(..., 1, IsNumberValid)` up to `Count` times. Each call starts with the full range, so values can repeat. The loop stops at the first call that finds nothing and returns what it has collected.

Each single-value search checks at most `min(range size, 1024)` candidates.

The batch methods map draws to integers differently from `RandomIntRange`. With the same seed, a batch is not guaranteed to match a loop of `RandomIntRange` calls.

### 6. Percentage Roll

`RandomPercentage`:

1. If `ChanceToWin` is nearly zero, sets `bWon = false` and returns without drawing.
2. If `ChanceToWin` is nearly `100`, sets `bWon = true` and returns without drawing.
3. Otherwise asserts that the subsystem exists, draws `GetFraction() * 100` through the subsystem's locked method, and sets `bWon` to `Roll <= ChanceToWin`.

Values below 0 always lose and values above 100 always win, but both still consume a draw.

### 7. Shuffle

`ShuffleArray` copies the input. If the copy has more than one element, it walks each index `i` and swaps it with an index drawn from `[i, Num - 1]`. The bounds are passed in reverse order and sorted by `RandomIntRange`. This is a standard Fisher–Yates shuffle. It consumes `Num` draws, including a final one that can only select the last element.

### 8. Navigation Point Helper

`GetRandomReachablePointInCircumference`:

1. Sets `bSuccess = false`. Returns if `Caller` is null, its world has no `UNavigationSystemV1`, or there is no default navigation data. The data is not created on demand.
2. Builds `NumOfPoints` evenly spaced points on the circle of `Radius` around `Origin`, at the origin's height. Points are on the edge of the circle, not inside it.
3. Projects each point with `ProjectPointToNavigation`, passing `FVector::ZeroVector` as the extent and no explicit filter.
4. For each projected point, builds an `FPathFindingQuery` from `Origin` on the default navigation data, disallows partial paths, and keeps the point only if `TestPathSync` succeeds.
5. If any points remain, picks one with `GenerateRandomNumbers(Num - 1, 0, 1)`, writes it to `OutLocation`, and sets `bSuccess = true`.

`OutLocation` is not written on failure. A `NumOfPoints` of zero or less produces no candidates and fails. The written value is the projected navmesh location, so it can differ from the point on the circle.

The call is synchronous and runs up to `NumOfPoints` path tests, so keep the count small when you call it often.

<!-- TODO: verify that the engine treats a zero extent as "use the nav data's default query extent" in ProjectPointToNavigation. -->

### Draws Consumed

Any call that draws shifts every later result. Use this table when you need a reproducible run.

 Call | Draws |
 :--- | :--- |
 `RandomFloat`, `GetFraction`, `RandomIntRange`, `RandomFloatRange` | 1 |
 `WithLockedStream` | Whatever the callback draws |
 Unique or repeated batch without a filter | 1 per returned value |
 Filtered batch | 1 per candidate checked |
 `RandomPercentage` | 0 at nearly 0 or nearly 100, otherwise 1 |
 `ShuffleArray` | `Num` if `Num > 1`, otherwise 0 |
 `GetRandomReachablePointInCircumference` | 1 on success, otherwise 0 |
 [Random Chance decorator](limen-global-random-stream-system-behavior-tree-nodes.md) | 1 per evaluation |

### Teardown

`Deinitialize()` only calls `Super::Deinitialize()`. It does not reset the stream pointer. The shared pointer is released when the subsystem object is destroyed.

## Decoupling & Extension Points

The system declares no interfaces, delegates, `BlueprintNativeEvent` hooks, or Gameplay Tags, and the subsystem methods are not virtual apart from `Initialize` and `Deinitialize`. The extension points are:

- The `IsNumberValid` predicate on the two filtered batch methods.
- `WithLockedStream()`, which lets you call `FRandomStream` members, or pass the stream to APIs that accept one, without leaving the lock.

```cpp
FVector Direction = FVector::ZeroVector;
ULimenGlobalRandomStreamSubsystem::Get()->WithLockedStream(
	[&Direction](FRandomStream& Stream) { Direction = Stream.VRand(); });
```

## Limitations & Edge Cases

### Thread Safety

The seed methods, the draw methods, and `WithLockedStream` take `RandomStreamSection`. The library helpers draw only through those methods.

The stream returned by `GetGlobalRandomStream()` is not protected: the lock is held only while the reference is copied. Draws through that reference are unguarded, and the reference itself uses non-thread-safe reference counting. The method is marked `UE_DEPRECATED(5.5, ...)` for this reason.

<warning>
<p>Replace <code>GetGlobalRandomStream()</code> with <code>WithLockedStream()</code>. While any code still holds and uses the old reference, the lock cannot protect the stream.</p>
</warning>

Batch methods and `ShuffleArray` lock once per draw, not once per batch. Draws from another thread can interleave with them and change their results for a given seed. The `IsNumberValid` predicate runs outside the lock.

### Ranges and Counts

- `RandomIntRange` relies on `FRandomStream::RandRange`, which computes the range size in `int32`. Keep `Max - Min + 1` within `MAX_int32`. The batch methods use `int64` and handle the full `int32` range.
- A large `Count` allocates accordingly. `GenerateValidRandomNumbers` reserves `Count` elements up front.

<!-- TODO: verify FRandomStream::RandRange overflow behavior for spans larger than MAX_int32 in the target engine version. -->

### Networking and Scope

- Nothing is replicated. Draw on the server and replicate the result when clients must agree.
- All worlds in one process share the stream, including a PIE server and clients that run in one process.

### Blueprint Metadata

`RandomPercentage` declares `meta=(WorldContext="WorldContext")` but has no parameter with that name.

<!-- BUG: ULimenGlobalRandomStreamUtils::RandomPercentage declares WorldContext metadata for a parameter that does not exist. -->

## Related
* [Quick Start: Random Stream](limen-global-random-stream-quickstart-random-stream.md)
* [`ULimenGlobalRandomStreamSubsystem` API Reference](limen-global-random-stream-api-ulimen-global-random-stream-subsystem.md)
* [`ULimenGlobalRandomStreamUtils` API Reference](limen-global-random-stream-api-ulimen-global-random-stream-utils.md)
* [Behavior Tree Nodes](limen-global-random-stream-system-behavior-tree-nodes.md)
* [Module Overview](limen-global-random-stream-overview.md)
