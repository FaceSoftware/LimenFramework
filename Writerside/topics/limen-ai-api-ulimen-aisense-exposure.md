# ULimenAISense_Exposure

| | |
| :--- | :--- |
| **Module** | `LimenAI` |
| **Header** | `#include "AISenses/LimenAISense_Exposure.h"` |
| **Inherits** | `UAISense` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

This `UAISense` subclass answers which horizontal directions around each configured listener have an unobstructed ray at least as long as the configured threshold. It belongs to Unreal's world-owned AI Perception system and is selected by `ULimenAISenseConfig_Exposure`. Producers report an exposure event to request an update; the sense scans each valid listener configured with this sense and registers stimuli for qualifying directions.

The implementation does not create its own manager or timer. The event payload currently only triggers the update: the scan does not read its location or magnitude, and scans use synchronous line traces.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `RegisteredEvents` | `TArray<FExposureSenseEvent>` | Empty | Private C++ member (not a `UPROPERTY`) | Pending valid event payloads. `RegisterEvent` appends to this array and requests an immediate update; `Update` uses only whether this array is non-empty to decide whether to bypass periodic due-time checks, then clears it without reading the payload values. |
| `NextScanTimes` | `TMap<FPerceptionListenerID, double>` | Empty | Private C++ member (not a `UPROPERTY`) | World-time deadline for each listener's next periodic scan. Updated after a scan when the configured interval is positive and cleared when the listener is removed. |

## Functions

### `ReportCustomEvent`

```cpp
static void ReportCustomEvent(UObject* WorldContextObject, const FVector& Location, float Magnitude = 0.f);
```
* **Specifiers:** `C++ only` (not a `UFUNCTION`)
* **Parameters:**
  * `WorldContextObject` — Valid object used to find the current world AI Perception system.
  * `Location` — World-space location stored in the event payload.
  * `Magnitude` — Payload magnitude; defaults to `0.f`.
* **Returns:** Nothing.
* **Behavior:** Returns without action if the context is invalid or the constructed event is invalid. If a current perception system exists, calls `OnEvent` with the event. If no system exists, it silently returns.

### `ULimenAISense_Exposure`

```cpp
ULimenAISense_Exposure();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Binds the sense's new-listener and listener-update delegates to `HandleListenerChanged`, and its listener-removed delegate to `HandleListenerRemoved`. The perception system owns the sense instance.

### `RegisterWrappedEvent`

```cpp
virtual void RegisterWrappedEvent(UAISenseEvent& PerceptionEvent) override;
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `PerceptionEvent` — Event object routed to this sense.
* **Returns:** Nothing.
* **Behavior:** Casts to `ULimenAISenseEvent_Exposure`. If the cast succeeds, forwards its payload to `RegisterEvent`; other event classes are ignored. It does not call the base implementation.

### `RegisterEvent`

```cpp
void RegisterEvent(const FExposureSenseEvent& Event);
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `Event` — Exposure event payload; invalid values are discarded.
* **Returns:** Nothing.
* **Behavior:** Appends valid payloads to `RegisteredEvents` and calls `RequestImmediateUpdate()`. Invalid payloads do not request an update.

### `Update`

```cpp
virtual float Update() override;
```
* **Specifiers:** `C++ only`; `protected`
* **Parameters:** None.
* **Returns:** The minimum delay until the next due periodic scan, or `SuspendNextUpdate` when no periodic scan is scheduled or there is no world.
* **Behavior:** Checks whether any events were queued, then clears `RegisteredEvents`. If there is a world, it iterates perception listeners and skips listeners without this sense, a valid perception component, a valid same-world body actor, or a valid `ULimenAISenseConfig_Exposure`. Without queued events, listeners with non-positive intervals are skipped, as are listeners whose recorded next-scan time is still in the future; the smallest remaining delay is returned to the perception system. A queued event bypasses those due-time checks and makes every eligible listener scan immediately. A scan with a positive interval records `CurrentTime + ScanInterval` as that listener's next scan time. The sense then gets the body's eye viewpoint and casts `RayCount` evenly spaced horizontal rays beginning on world +X, ignoring only the body actor. A ray qualifies when its hit distance (or full radius when unobstructed) is at least `MinExposedDistance`. Each qualifying ray registers a stimulus with strength `1.0`, source actor equal to the listener body, stimulus location at the hit point or ray endpoint, and receiver location equal to the listener's cached location. The eye rotation and event payload values are not used. If there is no world, it returns `SuspendNextUpdate` after clearing the queued events.

## Lifecycle & Usage Notes

The AI Perception system owns this object. Add the configuration to a listener's perception component before reporting events; if no current perception system/sense instance exists, the event will not cause a scan. Adding or updating a listener requests an immediate sense update, and removing one also removes its scheduled scan time. With a positive configured interval, the sense schedules periodic scans; non-positive intervals are event-driven. A queued valid event causes all eligible listeners to be scanned, not only listeners near the event location. The pending event array and scan-time map are transient C++ state, and scans run synchronously. Stimuli use the listener's own body actor as their source, not an external actor.

```cpp
ULimenAISense_Exposure::ReportCustomEvent(WorldContextObject, EventLocation, 0.f);
```

The event's location and magnitude do not affect the scan or resulting stimuli; reporting an event requests a scan of all eligible listeners in that sense instance, rather than only listeners near the event location.

## Related

* [Exposure Sense](limen-ai-system-exposure-sense.md)
* [Quick Start: Exposure Sense](limen-ai-quickstart-exposure-sense.md)
* [ULimenAISenseConfig_Exposure](limen-ai-api-ulimen-aisense-config-exposure.md)
* [FExposureSenseEvent](limen-ai-api-f-exposure-sense-event.md)