# EDirection3D

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintLibraries/LimenMath.h"` |
| **Inherits** | `uint8` enum class |
| **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

`EDirection3D` encodes six axis-aligned directions and a `None` value. The enum is used by inline direction conversion helpers in `LimenMath.h` and is a compact alternative to passing arbitrary vectors when the direction must be one of the coordinate axes.

## Values

| Value | Numeric value | Vector |
| :--- | :--- | :--- |
| `None` | `0` | Zero vector. |
| `Forward` | `1` | `FVector::ForwardVector` (+X). |
| `Backward` | `2` | `FVector::BackwardVector` (-X). |
| `Left` | `3` | `FVector::LeftVector` (-Y). |
| `Right` | `4` | `FVector::RightVector` (+Y). |
| `Up` | `5` | `FVector::UpVector` (+Z). |
| `Down` | `6` | `FVector::DownVector` (-Z). |
| `MAX` | `7` | Hidden sentinel, not a direction. |

## Functions

The header defines inline free helpers rather than enum methods:

### `DirectionAsInt`
```cpp
uint8 DirectionAsInt(EDirection3D Direction);
```
Returns the underlying byte value by direct cast.

### `GetOppositeDirection`
```cpp
EDirection3D GetOppositeDirection(EDirection3D Direction);
```
Pairs adjacent nonzero values: Forward/Backward, Left/Right, and Up/Down. `None` and values at/after `MAX` return `None`.

### `GetDirectionFromOrientation`
```cpp
EDirection3D GetDirectionFromOrientation(const FRotator& Orientation);
```
Converts the rotator's forward vector to a matching axis direction using `FVector::Equals`; returns `None` when no axis match is found.

### `GetDirectionVector`
```cpp
FVector GetDirectionVector(EDirection3D Direction);
```
Maps six direction values to the matching unit vector; other inputs return zero vector.

## Lifecycle & Usage Notes

`AllDirections`, `TopViewDirections`, and `SideViewDirections` are inline arrays in this header. Opposite lookup relies on the even/odd paired encoding; preserve those numeric pairings if extending the enum.

## Related
* [Math and String Utilities](limen-core-system-math-and-string.md)
* [Quick Start](limen-core-quickstart-math-and-string.md)
* [`ULimenMath`](limen-core-api-limen-math.md)