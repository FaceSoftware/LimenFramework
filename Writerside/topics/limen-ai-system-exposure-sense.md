# Exposure Sense

| | |
| :--- | :--- |
| **Module** | `LimenAI` |
| **Entry Point** | `ULimenAISense_Exposure`, enabled per listener by `ULimenAISenseConfig_Exposure` |
| **Dependencies** | `AIModule`, `Core` (public); `CoreUObject`, `Engine` (private) |

## Overview & Problem Solved

The Exposure Sense answers the question "in which directions is the space around this AI open?" For each listener, it casts evenly spaced horizontal rays from the pawn's eye point. A direction counts as *exposed* when its ray travels at least a minimum distance before something blocks it. Each exposed direction produces an AI Perception stimulus located at the far end of the clear ray.

It is a sense about **geometry**, not about other actors. Use Unreal's Sight sense to detect targets. Use this sense when an AI needs to know about long open lines around itself, for example to choose where to look or which side to avoid.

Each listener is scanned **periodically**, at the `ScanInterval` of its own configuration. You can also **force** a scan of every listener by reporting an exposure event, for example right after the level geometry changes.

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ULimenAISense_Exposure`](limen-ai-api-ulimen-aisense-exposure.md) | `UAISense` subclass. Schedules and runs the scans, accepts events, and registers stimuli. |
| [`ULimenAISenseConfig_Exposure`](limen-ai-api-ulimen-aisense-config-exposure.md) | `UAISenseConfig` subclass added to a perception component. Holds the per-listener scan settings. |
| [`FExposureSenseEvent`](limen-ai-api-f-exposure-sense-event.md) | `BlueprintType` struct holding a world location and a magnitude. Reporting a valid one forces a scan. |
| [`ULimenAISenseEvent_Exposure`](limen-ai-api-ulimen-aisense-event-exposure.md) | `UAISenseEvent` wrapper so the event can travel through Unreal's object-based event path. |

### Ownership

| Object | Owner |
| :--- | :--- |
| Sense instance | The world's `UAIPerceptionSystem`. One instance serves all listeners. |
| Sense configuration | Each `UAIPerceptionComponent` that lists it in its senses. |
| Pending events | The sense instance, in a private `TArray`, only until the next update. |
| Scan schedule | The sense instance, in a private `TMap` from listener ID to the world time of the next periodic scan. |

### Configuration

All properties are `EditDefaultsOnly, BlueprintReadOnly` in the `Exposure` category and are `protected` in C++.

| Property | Type | Default | Effect |
| :--- | :--- | :--- | :--- |
| `ScanRadius` | `float` | `2000.0` | Length of each ray, in world units. |
| `MinExposedDistance` | `float` | `1200.0` | A ray must travel at least this far to count as exposed. |
| `RayCount` | `int32` | `16` | Number of rays over 360 degrees. The default gives one ray every 22.5 degrees. |
| `ScanInterval` | `float` | `0.5` | Seconds between periodic scans of this listener. Zero or negative disables periodic scans, so the listener is scanned only when an event is reported. |
| `TraceChannel` | `TEnumAsByte<ECollisionChannel>` | `ECC_Visibility` | Collision channel of the line traces. |

The configuration also has the settings inherited from `UAISenseConfig`, such as Max Age.

None of the values are clamped. If `MinExposedDistance` is greater than `ScanRadius`, no direction can be exposed. If `RayCount` is zero or negative, no ray is cast. `GetRayCount()` returns `float` although the property is `int32`, and the sense converts it back to `int32`.

The system declares no Gameplay Tags, project settings, Data Assets, or delegates.

## Lifecycle & Data Flow

### Initialization

The module does nothing at startup. The perception system creates the sense when a perception component that uses `ULimenAISenseConfig_Exposure` is set up. The configuration's `GetSenseImplementation()` returns `ULimenAISense_Exposure::StaticClass()`.

The sense's constructor binds three engine listener delegates:

| Delegate | Handler | Effect |
| :--- | :--- | :--- |
| `OnNewListenerDelegate` | `HandleListenerChanged` | `RequestImmediateUpdate()` |
| `OnListenerUpdateDelegate` | `HandleListenerChanged` | `RequestImmediateUpdate()` |
| `OnListenerRemovedDelegate` | `HandleListenerRemoved` | Removes the listener's entry from the scan schedule. |

### Reporting an event

There are two entry paths, and both end in `RegisterEvent`:

1. **Direct:** `ULimenAISense_Exposure::ReportCustomEvent(WorldContextObject, Location, Magnitude)`
    1. Returns if the context object is invalid or `FExposureSenseEvent(Location, Magnitude).IsValid()` is false.
    2. Gets the current `UAIPerceptionSystem`. Returns if there is none.
    3. Calls `PerceptionSystem->OnEvent(...)`, which routes the payload to the sense instance.
2. **Wrapped:** a `ULimenAISenseEvent_Exposure` passed to the perception system reaches `RegisterWrappedEvent`. It casts the object, ignores other event classes, and forwards the payload.

`RegisterEvent` drops invalid payloads. For a valid one, it appends it to the pending queue and calls `RequestImmediateUpdate()`.

A payload is valid when the magnitude is finite, the location has no NaN or infinite component, and neither value equals the AI system's invalid sentinel. A default-constructed `FExposureSenseEvent` holds both sentinels and is invalid. A zero location with zero magnitude is valid.

### Scanning

`Update()` runs when a periodic scan is due, or on the next perception tick after an immediate update was requested:

1. Notes whether any events are pending, then clears the queue.
2. If the sense has no world, returns `SuspendNextUpdate`.
3. For each listener, skips it unless all of these hold: it has this sense, its perception component is valid, its body actor is valid and in the same world, and it has a `ULimenAISenseConfig_Exposure`.
4. **Only when no event was pending**, applies the schedule:
    * Skips the listener if its `ScanInterval` is zero or negative.
    * Skips the listener if its next scan time is still in the future, and keeps the remaining time as a candidate for the next update delay.
5. If `ScanInterval` is positive, sets the listener's next scan time to the current world time plus the interval.
6. Reads the body actor's eye location with `GetActorEyesViewPoint`. The eye rotation is not used.
7. For ray `i`, builds the direction from the angle `i * (360 / RayCount)` in the world XY plane, then runs `LineTraceSingleByChannel` to `ScanRadius`, ignoring the body actor.
8. The unblocked distance is the hit distance, or `ScanRadius` if nothing was hit.
9. If that distance is at least `MinExposedDistance`, registers a stimulus:
    * **Source actor:** the listener's own body actor.
    * **Strength:** `1.0`.
    * **Stimulus location:** the impact point, or the ray's end point if nothing was hit.
    * **Receiver location:** the listener's cached location.
10. Returns the shortest time until any listener's next scan, or `SuspendNextUpdate` if none is scheduled.

| Cause of the update | Listeners scanned |
| :--- | :--- |
| Periodic schedule | Those with a positive `ScanInterval` whose scan is due. |
| Reported event | All eligible listeners, including those with no positive interval. Positive-interval schedules restart from now. |
| Listener added or updated | Only those that are due. A new listener with a positive interval has no schedule yet, so it is due at once. |

The **location and magnitude of an event have no effect on the scan**. An event only means "scan now", and one event rescans every listener, not just those near the event location.

The schedule uses world time (`GetTimeSeconds()`), so it follows game pause and time dilation.

### Consuming the result

Stimuli arrive through the normal perception component API, such as `OnTargetPerceptionUpdated`. The actor passed to your handler is the AI's **own pawn**. Identify the sense with `Stimulus.Type == UAISense::GetSenseID<ULimenAISense_Exposure>()` and read `Stimulus.StimulusLocation`.

### Teardown

A removed listener's schedule entry is discarded by `HandleListenerRemoved`. Pending events are discarded at each update and hold no object references. The perception system owns the sense's lifetime, and the module's `ShutdownModule()` is empty.

## Decoupling & Extension Points

* Event producers only need `ReportCustomEvent`. They do not need a reference to any listener.
* Consumers only need the standard perception delegates.
* `TraceChannel` lets you decide what blocks exposure without changing code.
* `ULimenAISenseConfig_Exposure` can be subclassed to set the protected defaults in a constructor.
* `ULimenAISense_Exposure::Update()` is a `protected virtual` override, so a subclass can add to or replace the scan. The event queue, the schedule, and the listener handlers are `private`. A configuration subclass must override `GetSenseImplementation()` to return the sense subclass.
* The event wrapper's `Event` member is `protected` with no setter. From C++, only a subclass can fill it. A newly constructed wrapper carries the invalid default and is ignored.
* Nothing here is Blueprint callable. `ReportCustomEvent` is a C++ static without `UFUNCTION`.

## Limitations & Edge Cases

* **One stored stimulus per scan result.** All stimuli from a listener share the same source actor and sense, and a perception component keeps one stimulus per sense for each source. You cannot read the full set of exposed directions back from the component, and you should not rely on receiving one callback per exposed ray.

<!-- TODO: verify at runtime how many OnTargetPerceptionUpdated broadcasts one scan produces on the target engine version -->

* **Callbacks may not repeat.** The sense does not set `NotifyType`, so the engine's default decides whether a later successful scan calls your handler again. Do not use the callback as a per-scan tick.
* **Pawn missing at scan time.** A listener without a valid body actor is skipped and gets no schedule entry. If no other listener is scheduled, the sense suspends until an event is reported or a listener is added or updated. Report an event after a late possession.
<!-- TODO: verify whether possessing a pawn makes the engine update the perception listener on the target engine version -->
* **No "lost" stimulus.** A scan that finds nothing registers nothing. The previous stimulus stays until it expires, so set a Max Age on the configuration.
* **Horizontal only.** Rays are flat, and the first one points along world +X. They do not follow the pawn's facing or slopes, and they miss openings above and below eye height.
* **Only the body actor is ignored.** Attached actors, other pawns, and anything else that blocks the channel shortens a ray.
* **Early events are lost.** If no perception component has set up the sense yet, there is no sense instance to receive an event.
* **Cost.** Traces are synchronous, on the game thread: `RayCount` per listener per scan. Schedules are not deliberately staggered, so listeners that start together tend to scan in the same frame. Events reported before the same update share one scan, but events spread over many frames cause one full scan of all listeners each.
* **Interval precision.** Scans run on perception system ticks, so `ScanInterval` is a minimum spacing for periodic scans, not an exact period.
* **Networking.** Nothing is replicated. Scans and stimuli exist only where the perception system runs, normally the server.

## Related

* [Quick Start: Exposure Sense](limen-ai-quickstart-exposure-sense.md)
* [`ULimenAISense_Exposure` API Reference](limen-ai-api-ulimen-aisense-exposure.md)
* [Module Overview](limen-ai-overview.md)
