# FExposureSenseEvent

| | |
| :--- | :--- |
| **Module** | `LimenAI` |
| **Header** | `#include "AISenses/LimenAISense_Exposure.h"` |
| **Inherits** | None (plain C++ struct) |
| **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FExposureSenseEvent` is the payload shared by the exposure sense's direct and wrapped reporting paths. It contains a world-space location and a magnitude, and validates these against non-finite values and the AI system's invalid sentinels. The nested `FSenseClass` alias names `ULimenAISense_Exposure` for Unreal's sense-event integration. Reporting a valid payload queues an update, although the current sense scan does not use the payload values to filter or weight its scan.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Magnitude` | `float` | `FAISystem::InvalidRange` in the default constructor | `EditAnywhere, BlueprintReadWrite, Category = "Sense"` | Event magnitude. Validity requires a finite value different from `FAISystem::InvalidRange`. |
| `EventLocation` | `FVector` | `FAISystem::InvalidLocation` in the default constructor | `EditAnywhere, BlueprintReadWrite, Category = "Sense"` | World-space event position. Validity rejects NaN-containing and sentinel locations. |

## Functions

### `FExposureSenseEvent`

```cpp
FExposureSenseEvent();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** A struct value.
* **Behavior:** Initializes `Magnitude` and `EventLocation` to the AI system's invalid range and location sentinels, respectively, so the resulting event fails `IsValid()`.

### `FExposureSenseEvent`

```cpp
explicit FExposureSenseEvent(const FVector& InEventLocation, float InMagnitude = 0.f);
```
* **Specifiers:** `explicit`, `C++ only`
* **Parameters:**
  * `InEventLocation` — World-space location to store.
  * `InMagnitude` — Magnitude to store; defaults to `0.f`.
* **Returns:** A struct value.
* **Behavior:** Copies the supplied location and magnitude without validating them. Call `IsValid()` or use the explicit boolean conversion to test the result.

### `IsValid`

```cpp
bool IsValid() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `true` when the magnitude is finite and not the invalid-range sentinel, the location contains no NaN, and the location is not the invalid-location sentinel; otherwise `false`.
* **Behavior:** Does not mutate the payload.

### `operator bool`

```cpp
explicit operator bool() const;
```
* **Specifiers:** `explicit`, `C++ only`
* **Parameters:** None.
* **Returns:** The result of `IsValid()`.
* **Behavior:** Provides an explicit validity test in boolean contexts; it does not add validation beyond `IsValid()`.

## Lifecycle & Usage Notes

The default value is intentionally invalid. `ULimenAISense_Exposure::RegisterEvent` and `ReportCustomEvent` reject invalid events. The struct is a value type, so it has no UObject ownership or teardown behavior. Its event location and magnitude are currently stored in the queue but are not consumed by `Update()` before the queue is cleared.

## Related

* [Exposure Sense](limen-ai-system-exposure-sense.md)
* [Quick Start: Exposure Sense](limen-ai-quickstart-exposure-sense.md)
* [ULimenAISenseEvent_Exposure](limen-ai-api-ulimen-aisense-event-exposure.md)