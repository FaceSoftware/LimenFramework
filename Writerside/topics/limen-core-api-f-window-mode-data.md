# FWindowModeData

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintLibraries/LimenGraphicSettingsLibrary.h"` |
| **Inherits** | Plain reflected struct |
| **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FWindowModeData` pairs an Unreal window mode with its user-facing label. The graphics settings library uses it to populate window-mode UI choices and to convert selected display strings back into the engine mode. It is a value wrapper and does not apply or save settings itself.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `WindowModeTextRepresentation` | `FText` | Empty for default construction | `BlueprintReadOnly` | Human-readable mode label. |
| `WindowModeType` | `TEnumAsByte<EWindowMode::Type>` | Zero-valued engine mode | `BlueprintReadOnly`, `meta=(AllowPrivateAccess=true)` | Private wrapped engine window mode. |

## Functions

### `FWindowModeData`
```cpp
explicit FWindowModeData(EWindowMode::Type InWindowModeType);
explicit FWindowModeData(const FString& InWindowModeType);
FWindowModeData() = default;
```
* **Specifiers:** C++ constructors; default constructor is for UHT only.
* **Parameters:** Engine mode or exact display text `Fullscreen`, `Windowed Fullscreen`, or `Windowed`.
* **Returns:** None.
* **Behavior:** Enum construction maps the three supported modes to shared display labels and checks on other values. String construction recognizes only those exact strings; an unrecognized string leaves the stored enum at its default and the label empty.

### `GetWindowMode`
```cpp
EWindowMode::Type GetWindowMode() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Wrapped engine window mode.
* **Behavior:** Returns the stored mode.

## Lifecycle & Usage Notes

The string constructor does not return a validity flag. Only the exact three labels emitted by the library should be passed to `SetWindowMode`; other strings can resolve to the default enum value rather than producing a reported error.

## Related
* [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
* [Quick Start](limen-core-quickstart-graphics-and-pso.md)