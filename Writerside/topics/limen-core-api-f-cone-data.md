# FConeData

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Namespaces/LimenCoreMath.h"` |
| **Inherits** | Plain C++ struct |
| **Reflection** | Plain C++ (not `USTRUCT`) |

## Purpose & Role

`FConeData` represents a right circular cone by apex, axis orientation, full opening angle, and axial height. It is shared by cone traces and math sweeps, and lazily caches derived base/radius/volume values. The default instance is zeroed and invalid; construct it with `FromAngle` before querying cone geometry.

## Properties

All geometry and mutable caches are private; no public/protected member fields are exposed.

## Functions

### Constructors
```cpp
FConeData() = default;
FConeData(const FConeData& Other) = default;
~FConeData() = default;
```
* **Specifiers:** C++ special members.
* **Parameters:** Copy constructor takes another cone.
* **Returns:** None.
* **Behavior:** Default construction creates a zeroed invalid cone; copying copies source geometry and optional caches.

### `FromAngle`
```cpp
static FConeData FromAngle(const FVector& InApex, const FQuat& InOrientation,
    float InAngle, float InHeight);
```
* **Specifiers:** C++ static factory.
* **Parameters:** Apex; orientation whose forward axis points toward the base; full angle strictly between 0 and 180 degrees; positive height.
* **Returns:** New cone with supplied values.
* **Behavior:** Stores inputs without validating them. Call `IsPossible()` before using as trace geometry.

### `IsPossible`
```cpp
bool IsPossible() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** True for finite apex, normalized orientation, finite angle in `(0,180)`, and finite positive height.
* **Behavior:** Validates the parameters without modifying the cone.

### Geometry accessors
```cpp
const FVector& GetApex() const;
const FQuat& GetOrientation() const;
float GetAngle() const;
float GetHeight() const;
```
* **Specifiers:** C++ inline accessors.
* **Parameters:** None.
* **Returns:** References to apex/orientation and values for full angle/height.
* **Behavior:** Return stored geometry without validation or mutation.

### `GetBaseCenterPoint` / `GetSafeBaseCenterPoint`
```cpp
const FVector& GetBaseCenterPoint() const;
FVector GetSafeBaseCenterPoint() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Cached base center by const reference, or a fresh center by value.
* **Behavior:** Computes `Apex + Orientation.GetForwardVector() * Height`; the cached version stores the result on first query. Neither validates geometry.

### `GetHypotenuseLength`
```cpp
float GetHypotenuseLength() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Slant length from `sqrt(baseRadius² + height²)`.
* **Behavior:** Computes and caches the result on first use.

### `GetVolume`
```cpp
float GetVolume() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** `1/3 * PI * baseRadius² * height`.
* **Behavior:** Computes and caches the volume on first use.

### `GetBaseRadius`
```cpp
float GetBaseRadius() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Radius at the base, obtained by evaluating `GetRadiusAtHeight(Height)`.
* **Behavior:** Computes and caches on first use.

### `GetRadiusAtHeight`
```cpp
float GetRadiusAtHeight(float TestHeight) const;
```
* **Specifiers:** C++ only.
* **Parameters:** Distance from apex along cone axis.
* **Returns:** `TestHeight * tan(Angle / 2)` with the angle converted from degrees.
* **Behavior:** Uses full cone angle and does not clamp the height to the cone's actual extent.

## Lifecycle & Usage Notes

Derived values are cached in mutable optionals and are safe for repeated reads after construction. The geometry is immutable through public API, so cached values do not become stale unless the struct is modified internally. `FConeData` is not reflected/serializable by Unreal automatically.

## Related
* [Math and String Utilities](limen-core-system-math-and-string.md)
* [Quick Start](limen-core-quickstart-math-and-string.md)
* [`ULimenMath`](limen-core-api-limen-math.md)
* [`ULimenConeTraceComponent`](limen-core-api-limen-cone-trace-component.md)