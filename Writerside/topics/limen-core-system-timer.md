# Timer

 | |
 :--- | :--- |
 **Module** | `LimenCore` |
 **Entry Point** | `ULimenTimerComponent` (stopwatch), `UBTService_Timer` (AI countdown) |
 **Dependencies** | `LimenCore`, `Core`, `CoreUObject`, `Engine`, `AIModule` (behavior tree service only) |

## Overview & Problem Solved

The timer system contains two unrelated tools:

* `ULimenTimerComponent` is a replicated **stopwatch**. It records a start and an end timestamp and reports the elapsed time. It does not count down and has no expiry callback.
* `UBTService_Timer` is a behavior tree **countdown**. It sets a blackboard bool when a duration elapses.

For a gameplay callback after a delay, use the engine `FTimerManager`.

## Architecture & Key Components

The two types share no code. The component replicates two `FDateTime` values using the push model, so clients derive elapsed time locally without per-frame traffic. The service stores its deadline in per-instance node memory and uses world time.

 Type | Role |
 :--- | :--- |
 `ULimenTimerComponent` | Replicated start/stop timestamps with `OnStart` and `OnStop` delegates. |
 `FLimenTimerUpdate` | Dynamic multicast delegate carrying the component. |
 `UBTService_Timer` | Behavior tree service driving a blackboard key. |

## Lifecycle & Data Flow

1. **Initialization:**
    * The component disables ticking, replicates by default, and sets both times to `InvalidTime` (`FDateTime(-1)`).
    * On authority, `BeginPlay()` calls `ResetTimer()`. It does **not** start the timer.
    * The service defaults are: name `Timer Service`, `Interval = 0.1`, `Duration = 5.0`, `bLoop = false`. `InitializeFromAsset()` resolves `DoneKey` against the blackboard asset.
2. **Runtime Execution:**
    * `StartTimer()` resets, records `FDateTime::Now()`, and broadcasts `OnStart`.
    * `StopTimer()` records `FDateTime::Now()` as the end and broadcasts `OnStop`.
    * `GetCurrentTime()` returns zero with no start, `Now - Start` while running, and `End - Start` after stopping.
    * On clients, `OnRep_Start` and `OnRep_End` broadcast only when the new value is not `InvalidTime`.
    * When the service becomes relevant it sets the deadline to world time plus `Duration` and clears `DoneKey`.
    * Each service tick compares world time with the deadline. On expiry it sets `DoneKey` to `true`. With `bLoop` it schedules `Now + Duration`; otherwise it disarms.
3. **Teardown:** The component has no teardown logic. When the service ceases to be relevant it disarms and sets `DoneKey` to `false`.

## Decoupling & Extension Points

* `OnStart` and `OnStop` are `BlueprintAssignable`.
* `OnRep_Start()` and `OnRep_End()` are protected virtuals. Call `Super` to keep the broadcasts. They run only on replication.
* `UBTService_Timer` is exported and can be subclassed. `Duration`, `bLoop`, and `DoneKey` are protected, `EditAnywhere` properties.
* `Duration` is an `FValueOrBBKey_Float`, so it can be a constant or bound to a blackboard key.

## Limitations & Edge Cases

**Component**

* `ResetTimer()`, `StartTimer()`, and `StopTimer()` use `check()` for authority. Calling them on a client asserts, including from Blueprint.
* A `StartTimer()` issued before the component's `BeginPlay` is wiped on authority. The header comment saying `BeginPlay` starts the timer is incorrect.
* Timestamps come from `FDateTime::Now()`, the **local system clock** of the machine that runs the code, despite the "server time" comments. A client computing the elapsed time of a running timer subtracts the server's local time from its own. Different time zones or clock skew give wrong, even negative, results. Daylight saving or manual clock changes also affect the server itself.
* The timer ignores game pause and time dilation.
* `StopTimer()` on a timer that never started still sets the end and broadcasts `OnStop`. A second `StopTimer()` overwrites the end time.
* `ResetTimer()` broadcasts nothing, on the server or on clients.
* If a start and a stop arrive in the same network update, `IsTimerActive()` can already be `false` inside `OnStart`. A start/stop pair followed by a restart may be coalesced, so clients can miss events.
* There is no pause, resume, or end-time getter.
* <!-- TODO: verify FDateTime property replication on the target engine version; no LimenCore test covers networked replication -->

**Behavior tree service**

* `DoneKey` is reset to `false` when the node stops being relevant. A decorator that leaves the branch when the key is `true` will see it revert immediately.
* With `bLoop`, the key stays `true` after the first expiry and is never cleared between periods. Later expiries produce no value change for observers.
* The constructor adds no key type filter, so the editor can offer non-bool keys.
* If `DoneKey` is unset, the timer runs with no observable effect.
* The deadline restarts every time the node becomes relevant.
* Expiry is detected only on service ticks, so it can be late by up to one tick interval. Looping drifts because the next deadline is based on the current time. <!-- TODO: verify the effective interval including the inherited UBTService RandomDeviation -->
* A duration of zero fires on the first tick. A negative duration large enough to make the deadline negative never fires.
* World time stops while the game is paused and follows time dilation, unlike the component.

## Related

* [Quick Start: Timer](limen-core-quickstart-timer.md)
* [Module Overview](limen-core-module-overview.md)
