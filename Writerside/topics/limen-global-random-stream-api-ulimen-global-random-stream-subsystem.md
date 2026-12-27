# ULimenGlobalRandomStreamSubsystem

 | |
 :--- | :--- |
 **Module** | `LimenGlobalRandomStream` |
 **Header** | `#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"` |
 **Inherits** | `UEngineSubsystem` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenGlobalRandomStreamSubsystem` owns the module's single `FRandomStream` and exposes seeded draws to C++ and Blueprint callers. It is an engine-wide subsystem rather than a world- or actor-owned stream, so callers across worlds in the same process access the same sequence. It is appropriate when several systems need draws from one explicitly seedable sequence; it is not a replicated source of randomness, and independent processes do not share state.

The public aliases `FRandomStreamRef` and `FRandomStreamPtr` are respectively a `TSharedRef` and `TSharedPtr` using `ESPMode::NotThreadSafe`. The subsystem serializes its own draw and seed operations with a critical section, but a reference returned by `GetGlobalRandomStream()` can be used after that lock has been released. Callers must not infer that operations performed directly through that reference are synchronized.

## Properties

The class declares no public or protected properties. Its private implementation state is a shared pointer to the stream and an `FCriticalSection` used around initialization, seeding, and draws performed by subsystem methods.

## Functions

### `Get`

```cpp
static ULimenGlobalRandomStreamSubsystem* Get();
```
* **Specifiers:** C++ static function; not a `UFUNCTION`.
* **Parameters:** None.
* **Returns:** The subsystem returned by `GEngine->GetEngineSubsystem<ULimenGlobalRandomStreamSubsystem>()`.
* **Behavior:** Fetches the engine subsystem through the global engine pointer. The implementation does not check `GEngine` or the returned subsystem for null.

### `Initialize`

```cpp
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
```
* **Specifiers:** C++ override of the subsystem lifecycle method.
* **Parameters:** `Collection` — subsystem collection passed by Unreal; forwarded to the base implementation.
* **Returns:** Nothing.
* **Behavior:** Calls `Super::Initialize`, selects seed `0` in editor builds and otherwise XORs the UTC Unix timestamp with platform cycle count, then creates the shared `FRandomStream` while holding the critical section.

### `Deinitialize`

```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** C++ override of the subsystem lifecycle method.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls `Super::Deinitialize()`. It does not explicitly reset the private shared pointer or otherwise modify stream state.

### `SetSeed`

```cpp
void SetSeed(const int32 Seed);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`.
* **Parameters:** `Seed` — integer seed to initialize the current stream with.
* **Returns:** Nothing.
* **Behavior:** Acquires the subsystem's critical section and calls `FRandomStream::Initialize(Seed)`. Subsequent subsystem draws use the reseeded sequence.

### `SetSeedWithCurrentTime`

```cpp
void SetSeedWithCurrentTime();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Locks the stream and calls `FRandomStream::Initialize(NAME_None)`; this module does not calculate or pass an explicit integer seed here. The header describes this operation as seeding from the current time, while the exact `NAME_None` behavior belongs to Unreal Engine's implementation. <!-- TODO: verify the engine behavior of FRandomStream::Initialize(NAME_None). -->

### `GetGlobalRandomStream`

```cpp
FRandomStreamRef GetGlobalRandomStream();
```
* **Specifiers:** C++ only; `UE_DEPRECATED(5.5, "GetGlobalRandomStream() lets the stream escape its lock. Use WithLockedStream() instead.")`.
* **Parameters:** None.
* **Returns:** A shared reference to the underlying stream.
* **Behavior:** Locks while converting the subsystem's shared pointer to a shared reference, then returns that reference. The lock does not remain held while the caller uses the stream.

### `WithLockedStream`

```cpp
void WithLockedStream(TFunctionRef<void(FRandomStream&)> Callback);
```
* **Specifiers:** C++ only.
* **Parameters:** `Callback` — callable invoked with the underlying stream by reference; it must not retain or use that reference after the callback returns.
* **Returns:** Nothing.
* **Behavior:** Acquires the subsystem's critical section, invokes the callback with the stream, and releases the lock when the callback completes. The callback runs while the lock is held, including for its entire duration.

### `RandomFloat`

```cpp
float RandomFloat();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The next `FRandomStream::FRand()` result.
* **Behavior:** Locks the stream and draws a floating-point value in the stream's default range.

### `GetFraction`

```cpp
float GetFraction();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, BlueprintPure)`.
* **Parameters:** None.
* **Returns:** The next fraction from `FRandomStream::GetFraction()`.
* **Behavior:** Locks the stream and consumes one draw from it.

### `RandomIntRange`

```cpp
int32 RandomIntRange(const int32 RangeStart, const int32 RangeEnd);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, BlueprintPure)`.
* **Parameters:** `RangeStart`, `RangeEnd` — integer endpoints; either order is accepted.
* **Returns:** A random integer in the inclusive normalized range.
* **Behavior:** Sorts the endpoints into ascending order, locks the stream, and calls `FRandomStream::RandRange`.

### `RandomIntRange<T>`

```cpp
template <typename T>
T RandomIntRange(const int32 RangeStart, const int32 RangeEnd);
```
* **Specifiers:** C++ template; not a `UFUNCTION`.
* **Parameters:** `RangeStart`, `RangeEnd` — forwarded to the `int32` overload.
* **Returns:** The result of the `int32` overload converted with `static_cast<T>`.
* **Behavior:** Performs no additional range handling or draws; all random behavior is in the non-template overload.

### `RandomFloatRange`

```cpp
float RandomFloatRange(const float RangeStart, const float RangeEnd);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, BlueprintPure)`.
* **Parameters:** `RangeStart`, `RangeEnd` — floating-point endpoints; either order is accepted.
* **Returns:** A random floating-point value produced by `FRandomStream::FRandRange` over the normalized endpoints.
* **Behavior:** Normalizes the endpoints, locks the stream, and performs one bounded draw.

### `GenerateRandomUniqueNumbers`

```cpp
TArray<int32> GenerateRandomUniqueNumbers(const int32 RangeStart, const int32 RangeEnd, const int32 Count);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`.
* **Parameters:** `RangeStart`, `RangeEnd` — inclusive integer bounds; `Count` — maximum requested number of values.
* **Returns:** Unique values from the normalized inclusive range. Returns an empty array for non-positive `Count`; if `Count` exceeds range capacity, at most the range capacity can be returned.
* **Behavior:** Delegates to `GenerateValidRandomUniqueNumbers` with a predicate that accepts every candidate. Candidate selection uses a sparse shuffle so it does not allocate the entire integer range.

### `GenerateRandomNumbers`

```cpp
TArray<int32> GenerateRandomNumbers(const int32 RangeStart, const int32 RangeEnd, const int32 Count);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`.
* **Parameters:** `RangeStart`, `RangeEnd` — inclusive integer bounds; `Count` — number of values requested.
* **Returns:** Up to `Count` integers in the normalized inclusive range; an empty array when `Count` is non-positive or no valid draw is available.
* **Behavior:** Delegates to `GenerateValidRandomNumbers` with an always-true predicate. Repeated values are allowed because each requested draw is selected in a separate single-value request.

### `GenerateValidRandomUniqueNumbers`

```cpp
TArray<int32> GenerateValidRandomUniqueNumbers(
    const int32 RangeStart,
    const int32 RangeEnd,
    const int32 Count,
    const TFunction<bool(const int32)>& IsNumberValid = [](const int32) { return true; });
```
* **Specifiers:** C++ only.
* **Parameters:** `RangeStart`, `RangeEnd` — inclusive integer bounds; `Count` — maximum number of acceptable unique values; `IsNumberValid` — predicate evaluated for each sampled candidate, defaulting to accept all values.
* **Returns:** The valid unique candidates found, possibly fewer than requested. Non-positive `Count` returns an empty array.
* **Behavior:** Normalizes the range and caps the target at the range's capacity. It uses a sparse-shuffle map to visit candidates without replacement and avoids allocating an array proportional to the range size. Predicate attempts are bounded by the smaller of the remaining range and `max(1024, TargetCount * 64)`; the method returns partial results if the bound is reached. The stream is locked only while obtaining each random slot, not during the full batch or predicate evaluation.

### `GenerateValidRandomNumbers`

```cpp
TArray<int32> GenerateValidRandomNumbers(
    const int32 RangeStart,
    const int32 RangeEnd,
    const int32 Count,
    const TFunction<bool(const int32)>& IsNumberValid = [](const int32) { return true; });
```
* **Specifiers:** C++ only.
* **Parameters:** `RangeStart`, `RangeEnd` — inclusive integer bounds; `Count` — maximum number of results; `IsNumberValid` — candidate predicate, defaulting to accept all values.
* **Returns:** Up to `Count` valid values, or an empty array when `Count` is non-positive or the first requested value cannot be found.
* **Behavior:** Repeats `Count` times, asking `GenerateValidRandomUniqueNumbers` for one valid candidate. It stops at the first empty single-value result. Since uniqueness is scoped to each one-value request, values may repeat across the returned array. Predicate rejection can result in a partial array.

## Lifecycle & Usage Notes

Unreal creates and initializes this `UEngineSubsystem`; callers should use `Get()` after engine subsystem initialization rather than construct it directly. Editor builds begin with seed `0`, while non-editor builds begin with a seed derived from UTC time and platform cycles. To obtain reproducible behavior, explicitly call `SetSeed` and keep the order and number of draws consistent.

Subsystem methods that draw or reseed take the critical section. `GetGlobalRandomStream()` returns a non-thread-safe shared reference after releasing that section, so direct calls on it (including calls made by another helper) are not protected against concurrent draws or reseeding.

```cpp
#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"

if (ULimenGlobalRandomStreamSubsystem* Random = ULimenGlobalRandomStreamSubsystem::Get())
{
    Random->SetSeed(12345);
    const int32 Roll = Random->RandomIntRange(1, 100);
}
```

## Related
* [Random Stream System](limen-global-random-stream-system-random-stream.md)
* [Random Stream Quick Start](limen-global-random-stream-quickstart-random-stream.md)
* [Blueprint Utilities API](limen-global-random-stream-api-ulimen-global-random-stream-utils.md)