# ULimenAISenseEvent_Exposure

| | |
| :--- | :--- |
| **Module** | `LimenAI` |
| **Header** | `#include "AISenses/LimenAISenseEvent_Exposure.h"` |
| **Inherits** | `UAISenseEvent` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

This UObject wrapper carries an `FExposureSenseEvent` through Unreal's object-based AI Perception event path. When the exposure sense receives the wrapper, it checks its class and forwards the payload to `ULimenAISense_Exposure::RegisterEvent`. Use the direct static reporting function when an object wrapper is unnecessary; this type does not itself perform a scan.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Event` | `FExposureSenseEvent` | Default-constructed invalid event | `EditAnywhere, Category = "Sense"` | The exposure location and magnitude passed to the sense. The default payload uses the AI system's invalid sentinels and is rejected by `RegisterEvent`. |

## Functions

### `GetSenseID`

```cpp
virtual FAISenseID GetSenseID() const override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** The AI sense identifier for `ULimenAISense_Exposure`.
* **Behavior:** Calls `UAISense::GetSenseID<ULimenAISense_Exposure>()`, associating this wrapper with the custom exposure sense.

### `GetExposureEvent`

```cpp
const FExposureSenseEvent& GetExposureEvent() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** A const reference to the stored `Event`.
* **Behavior:** Inline accessor; it does not copy, validate, or modify the payload.

## Lifecycle & Usage Notes

The event wrapper is passed to the perception system, which uses `GetSenseID()` to route it to the exposure sense. `Event` is protected and has no setter in this class, so C++ producers can populate it through a subclass; a newly constructed instance retains the invalid default payload. The sense ignores wrapper objects of other classes.

## Related

* [Exposure Sense](limen-ai-system-exposure-sense.md)
* [Quick Start: Exposure Sense](limen-ai-quickstart-exposure-sense.md)
* [FExposureSenseEvent](limen-ai-api-f-exposure-sense-event.md)