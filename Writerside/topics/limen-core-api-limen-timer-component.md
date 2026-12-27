# ULimenTimerComponent

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Components/LimenTimerComponent.h"` |
| **Inherits** | `UActorComponent` |
| **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

This replicated component records absolute `FDateTime` start/end timestamps and exposes elapsed time plus start/stop notifications. It is a server-authoritative record, not a ticking countdown: elapsed time is calculated on query. Use it when clients need replicated timing state associated with an actor; use the behavior-tree timer for AI node timing.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `InvalidTime` | `const FDateTime` | `FDateTime(-1)` | `inline static` | Sentinel for unset start/end. |
| `OnStart` | `FLimenTimerUpdate` | Unbound | `BlueprintAssignable` | Broadcast when start is recorded, including client RepNotify. |
| `OnStop` | `FLimenTimerUpdate` | Unbound | `BlueprintAssignable` | Broadcast when end is recorded, including client RepNotify. |

Private `Start` and `End` fields are replicated using their respective RepNotify functions.

## Functions

### `ULimenTimerComponent`
```cpp
ULimenTimerComponent();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Disables component ticking, enables replication by default, and initializes start/end timestamps to the sentinel.

### `GetLifetimeReplicatedProps`
```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** C++ override.
* **Parameters:** Unreal replicated-property output array.
* **Returns:** None.
* **Behavior:** Registers `Start` and `End` as push-based replicated properties with their RepNotify callbacks.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base; on authority, calls `ResetTimer`. This guarantees an unset initial timer on the server but does not broadcast a reset event.

### `ResetTimer`
```cpp
UFUNCTION(BlueprintCallable)
void ResetTimer();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Requires owner authority (checked), sets both timestamps to sentinel, and marks both properties dirty. It broadcasts neither delegate.

### `StartTimer`
```cpp
UFUNCTION(BlueprintCallable)
void StartTimer();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Requires authority, resets both timestamps, records `FDateTime::Now()` as start, marks it dirty, then broadcasts `OnStart` locally.

### `StopTimer`
```cpp
UFUNCTION(BlueprintCallable)
void StopTimer();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Requires authority, records current time as end, marks it dirty, and broadcasts `OnStop`. There is no guard against stopping an unset or already stopped timer.

### `GetCurrentTime`
```cpp
UFUNCTION(BlueprintCallable)
FTimespan GetCurrentTime() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Zero when start is unset; current local `Now - Start` when active; `End - Start` after stop.
* **Behavior:** Computes from absolute timestamps on demand. Client values depend on local system clock being comparable with the timestamp source.

### `GetStartTime`
```cpp
UFUNCTION(BlueprintCallable)
FDateTime GetStartTime() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Stored start timestamp, including `InvalidTime` when unset.
* **Behavior:** Returns the replicated field.

### `IsTimerActive`
```cpp
UFUNCTION(BlueprintCallable)
bool IsTimerActive() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** True when start is not sentinel and end is sentinel.
* **Behavior:** Checks timestamps without changing state.

### `OnRep_Start` / `OnRep_End`
```cpp
UFUNCTION() virtual void OnRep_Start();
UFUNCTION() virtual void OnRep_End();
```
* **Specifiers:** Protected UFUNCTION RepNotify handlers.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** `OnRep_Start` broadcasts `OnStart` when received start is valid; `OnRep_End` broadcasts `OnStop` when received end is valid. Replication of sentinel values does not broadcast.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnStart` | `FLimenTimerUpdate(Component)` | Locally after authoritative `StartTimer`; on clients after a non-sentinel replicated start. |
| `OnStop` | `FLimenTimerUpdate(Component)` | Locally after authoritative `StopTimer`; on clients after a non-sentinel replicated end. |

## Lifecycle & Usage Notes

Start, stop, and reset must run on the authoritative owner; the code uses `check` rather than silently rejecting client calls. Absolute date/time replication is not a network clock synchronization mechanism. Reset replicates but intentionally does not notify via the start/stop delegates.

## Related
* [Timer System](limen-core-system-timer.md)
* [Quick Start](limen-core-quickstart-timer.md)