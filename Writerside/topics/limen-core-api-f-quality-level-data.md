# FQualityLevelData

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintLibraries/LimenGraphicSettingsLibrary.h"` |
| **Inherits** | Plain reflected struct |
| **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

This wrapper couples an `EQualityLevel` with a UI display label and provides the corresponding integer expected by `UGameUserSettings`. The graphics settings functions use it when returning quality values and when callers set individual scalability categories. It is a value type, not a settings manager.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `LevelTextRepresentation` | `FText` | Default empty text | `BlueprintReadOnly` | Display label such as `High`, `Custom`, or empty for an unrecognized string. |
| `Level` | `TEnumAsByte<EQualityLevel>` | `Undefined` | `BlueprintReadOnly`, `meta=(AllowPrivateAccess=true)` | Private wrapped enum returned by getters and converted to the engine integer. |

## Functions

### `FQualityLevelData`
```cpp
explicit FQualityLevelData(int32 InLevel);
explicit FQualityLevelData(EQualityLevel InLevel);
explicit FQualityLevelData(const FString& InLevel);
FQualityLevelData() = default;
```
* **Specifiers:** C++ constructors; default constructor is for UHT only.
* **Parameters:** Integer values supported are `-1` and `0..4`; enum input should be a valid `EQualityLevel`; string input is case-sensitive and must match a display name.
* **Returns:** None.
* **Behavior:** Integer and enum constructors map supported values to display text; unsupported values trigger `checkNoEntry()`. String construction recognizes `Low`, `Medium`, `High`, `Epic`, `Cinematic`, and `Custom`; an unrecognized string leaves the level `Undefined` and text empty.

### `GetQualityLevel`
```cpp
EQualityLevel GetQualityLevel() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Wrapped quality enum.
* **Behavior:** Returns the stored level.

### `GetUEQualityLevel`
```cpp
int32 GetUEQualityLevel() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Integer cast of the stored enum, matching scalability APIs.
* **Behavior:** Performs a direct enum-to-int cast, including `Undefined` if the value was not parsed.

## Lifecycle & Usage Notes

No lifecycle or ownership is involved. Validate string input by checking `GetQualityLevel()` before applying it; unknown text is represented as `Undefined`, and the library's `SetOverallQualityLevel` ignores values not in its supported list.

## Related
* [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
* [Quick Start](limen-core-quickstart-graphics-and-pso.md)
* [`EQualityLevel`](limen-core-api-e-quality-level.md)