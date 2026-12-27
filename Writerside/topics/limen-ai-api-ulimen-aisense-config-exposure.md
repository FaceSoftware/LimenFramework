# ULimenAISenseConfig_Exposure

| | |
| :--- | :--- |
| **Module** | `LimenAI` |
| **Header** | `#include "AISenses/LimenAISenseConfig_Exposure.h"` |
| **Inherits** | `UAISenseConfig` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

This configuration selects `ULimenAISense_Exposure` as the implementation of a listener's custom AI Perception sense. Add an instance to an AI Perception component's sense configuration and set its ray length, exposure threshold, ray count, collision channel, and scan interval. The values belong to each configured listener; the configuration does not own the sense instance or initiate scans itself. `ULimenAISense_Exposure` reads these values when scheduling and performing scans.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `ScanRadius` | `float` | `2000.0f` | `EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure"` | Maximum length of each horizontal world-space ray, in Unreal units. |
| `MinExposedDistance` | `float` | `1200.0f` | `EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure"` | Minimum hit distance for a ray to register an exposed-direction stimulus. |
| `RayCount` | `int32` | `16` | `EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure"` | Number of rays distributed around 360 degrees. No clamping is performed. |
| `ScanInterval` | `float` | `0.5f` | `EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure"` | Interval in seconds used to schedule periodic scans. A non-positive value disables periodic scans for that listener; it can still be scanned when an event requests an update. |
| `TraceChannel` | `TEnumAsByte<ECollisionChannel>` | `ECC_Visibility` | `EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure"` | Collision channel queried by each line trace. |

## Functions

### `ULimenAISenseConfig_Exposure`

```cpp
ULimenAISenseConfig_Exposure();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The constructor has an empty body. The configuration values come from the in-class property initializers above.

### `GetSenseImplementation`

```cpp
virtual TSubclassOf<UAISense> GetSenseImplementation() const override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `ULimenAISense_Exposure::StaticClass()` as a `TSubclassOf<UAISense>`.
* **Behavior:** Identifies the custom sense implementation used by Unreal's perception system.

### `GetScanRadius`

```cpp
float GetScanRadius() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** The configured `ScanRadius`.
* **Behavior:** Reads the property without validation or transformation.

### `GetMinExposedDistance`

```cpp
float GetMinExposedDistance() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** The configured `MinExposedDistance`.
* **Behavior:** Reads the property without validation or transformation.

### `GetRayCount`

```cpp
float GetRayCount() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `RayCount` converted from `int32` to `float`.
* **Behavior:** Returns the property without validation; the sense converts this returned value to an integer for its ray loop.

### `GetScanInterval`

```cpp
float GetScanInterval() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** The configured `ScanInterval`.
* **Behavior:** Returns the value directly. The sense uses it to skip scans until a listener's scheduled time and to calculate the next update delay.

### `GetTraceChannel`

```cpp
ECollisionChannel GetTraceChannel() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** The configured collision channel.
* **Behavior:** Returns `TraceChannel` for use by exposure line traces.

## Lifecycle & Usage Notes

The perception component owns its sense configuration, while the world's perception system owns the corresponding sense instance. Configure values before the component is set up. Values are not clamped: a threshold above the radius prevents any ray from qualifying, and a zero or negative ray count produces no iterations in the sense's scan loop. A positive `ScanInterval` schedules recurring scans; a zero or negative interval makes scans event-driven only.

## Related

* [Exposure Sense](limen-ai-system-exposure-sense.md)
* [Quick Start: Exposure Sense](limen-ai-quickstart-exposure-sense.md)