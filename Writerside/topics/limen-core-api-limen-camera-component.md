# ULimenCameraComponent

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Components/LimenCameraComponent.h"` |
| **Inherits** | `UCameraComponent` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

This camera component extends Unreal's camera component with control-rotation tilt, optional rotation interpolation, third-/first-person zoom target values and notifications, and a depth-of-field trace helper. It is intended for a pawn/camera setup whose view is driven by the owning player controller. The actual `GetCameraView` implementation updates tilt/inertia and the view transform, but does not apply the stored zoom targets or dynamic-DOF settings; treat those controls as incomplete in this revision.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnCameraZoomValueChanged` | `FZoomDelegate` | Unbound | `BlueprintAssignable` | Broadcast with this camera and the changed third-person target FOV. |
| `OnFirstPersonZoomValueChanged` | `FZoomDelegate` | Unbound | `BlueprintAssignable` | Broadcast with this camera and the changed first-person target FOV. |
| `TiltFunction` | `ETiltFunction` | `EaseIn` | `EditAnywhere, BlueprintReadOnly, Category="Tilt"` | Selects linear or ease-in tilt response. |
| `MaxCameraTilt` | `float` | `20` | `EditAnywhere, BlueprintReadOnly, ClampMin=0` | Configured max tilt; current implementation does not read this field. |
| `TiltStrength` | `float` | `1.f` | `EditAnywhere, BlueprintReadOnly, ClampMin=0` | Multiplies wrapped control-yaw delta before tilt interpolation. |
| `CameraTiltRecoverSpeed` | `float` | `30` | `EditAnywhere, BlueprintReadOnly, ClampMin=0` | Interpolation speed used by tilt helpers. |
| `bInvertTilt` | `bool` | `true` after constructor assignments | `EditAnywhere, BlueprintReadOnly` | Negates the yaw delta when true. |
| `bEnableTilt` | `bool` | `true` | `EditAnywhere, BlueprintReadOnly` | Configuration gate copied to runtime tilt enable at `BeginPlay`. |
| `bEnableZoom` | `bool` | Not explicitly assigned in constructor | `EditAnywhere, BlueprintReadOnly` | Gate checked by zoom mutators. |
| `CameraZoomRange` | `FFloatRange` | Not explicitly assigned in constructor | `EditAnywhere, BlueprintReadOnly` | Third-person range used by zoom conversion/clamping. |
| `FirstPersonZoomRange` | `FFloatRange` | Not explicitly assigned in constructor | `EditAnywhere, BlueprintReadOnly` | First-person range used by zoom conversion/clamping. |
| `ZoomMultiplier` | `float` | `.1f` | `EditAnywhere, BlueprintReadOnly` | Scales additive zoom input. |
| `CameraZoomInterpolationSpeed` | `float` | `10.f` | `EditAnywhere, BlueprintReadOnly, ClampMin=0` | Configured third-person zoom interpolation speed; not used by current view update. |
| `FirstPersonZoomInterpolationSpeed` | `float` | `10.f` | `EditAnywhere, BlueprintReadOnly, ClampMin=0` | Configured first-person zoom interpolation speed; not used by current view update. |
| `bEnableRotationInertia` | `bool` | `false` | `EditAnywhere, BlueprintReadOnly` | Enables `RInterpTo` for the local controller's camera rotation. |
| `InterpolationSpeed` | `float` | `10.f` | `EditAnywhere, BlueprintReadOnly, ClampMin=0` | Rotation interpolation speed. |
| `bEnableDynamicDOF` | `bool` | `false` | `EditAnywhere, Category="Dynamic DOF"` | Runtime switch setter exists, but `GetCameraView` does not use it. |
| `MinFocalDistance` | `float` | `0.f` | `EditAnywhere, ClampMin=0` | Offset from camera before DOF trace begins. |
| `MaxFocalDistance` | `float` | `100000.f` | `EditAnywhere, ClampMin=0` | Distance used to form the DOF trace endpoint and miss result. |
| `InterpSpeed` | `float` | `10.f` | `EditAnywhere, ClampMin=0` | Configured focal interpolation speed; not used by current view update. |
| `ViewPointTraceChannel` | `TEnumAsByte<ECollisionChannel>` | `ECC_Camera` | `EditAnywhere` | Collision channel used by the DOF trace. |
| `TraceQueryParams` | `FCollisionQueryParams` | Default initialized | C++ protected member | Parameters passed to the DOF line trace. |

## Functions

### `ULimenCameraComponent`
```cpp
ULimenCameraComponent();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Enables ticking at a 1/30-second interval and auto-activation; disables pawn-control rotation by default. Sets tilt, zoom multiplier/interpolation, inertia and DOF defaults, caches base FOV values, and sets `bInvertTilt` to true (it is assigned false earlier, then true).

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base, caches base/target FOV and pawn-control-rotation setting, copies `bEnableTilt` into the runtime tilt flag, caches first player controller and relative rotation, and selects the configured tilt helper.

### `GetCameraView`
```cpp
virtual void GetCameraView(float DeltaTime, FMinimalViewInfo& DesiredView) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `DeltaTime` is frame time; `DesiredView` receives the final view data.
* **Returns:** None.
* **Behavior:** Calls the base and handles XR. For local pawn-control rotation, optionally interpolates rotation and applies roll from wrapped yaw delta and selected tilt curve. Copies component or additive-offset transform, FOV/projection/post-process/overscan settings, and previous motion-vector transform into `DesiredView`. It does not update `FieldOfView` from target zoom values or apply dynamic DOF.

### `SetTiltEnabled`, `SetCameraRotationInertiaEnabled`, `SetDynamicDOFEnabled`
```cpp
void SetTiltEnabled(bool bEnabled);
void SetCameraRotationInertiaEnabled(bool bEnabled);
void SetDynamicDOFEnabled(bool bEnabled);
```
* **Specifiers:** Inline C++ setters.
* **Parameters:** Enable/disable value.
* **Returns:** None.
* **Behavior:** Assigns the corresponding runtime tilt flag or configuration flag. The DOF setter changes a flag not consumed by `GetCameraView`.

### `AddCameraZoom` / `SetCameraZoom`
```cpp
virtual void AddCameraZoom(float Amount);
virtual void SetCameraZoom(float Amount);
```
* **Specifiers:** `AddCameraZoom` is `BlueprintCallable`; both are virtual C++ methods.
* **Parameters:** Additive amount or new target zoom value.
* **Returns:** None.
* **Behavior:** Return immediately if zoom is disabled. Additive input uses `ZoomMultiplier`, converts through the configured range, clamps the target to range bounds, and broadcasts only when the target changes. Set converts the supplied amount to FOV and broadcasts on change; it does not clamp in this setter. The stored target is not applied in `GetCameraView` in this implementation.

### `AddFirstPersonZoom` / `SetFirstPersonZoom`
```cpp
virtual void AddFirstPersonZoom(float Amount);
virtual void SetFirstPersonZoom(float Amount);
```
* **Specifiers:** `AddFirstPersonZoom` is `BlueprintCallable`; both are virtual C++ methods.
* **Parameters:** Additive first-person amount or new first-person target.
* **Returns:** None.
* **Behavior:** Same target-FOV conversion and notification pattern as third-person zoom, using `FirstPersonZoomRange`. Additive setter clamps; direct setter does not. Current view update does not apply these target values.

### `GetCameraZoomRange`
```cpp
FFloatRange GetCameraZoomRange() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Configured third-person range by value.
* **Behavior:** Returns `CameraZoomRange`.

### `GetCurrentCameraZoom` / `GetCurrentFirstPersonZoom`
```cpp
float GetCurrentCameraZoom() const;
float GetCurrentFirstPersonZoom() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Normalized calculation based on current camera/first-person FOV and respective range.
* **Behavior:** Uses current `FieldOfView`/`FirstPersonFieldOfView`, not the stored target. The formulas divide by the range span and do not guard a zero-width range.

### Zoom/FOV conversion helpers
```cpp
float CameraZoomToFOV(float InZoom);
float FirstPersonZoomToFOV(float InZoom);
float CameraFOVToZoom(float InFOV);
float FirstPersonFOVToZoom(float InFOV);
```
* **Specifiers:** C++ only.
* **Parameters:** Zoom or FOV value to convert.
* **Returns:** Scaled value using the respective range's upper bound.
* **Behavior:** Multiplication maps zoom to FOV; division maps FOV to zoom. No zero-upper-bound check is performed.

### `GetDOFLookAtDistance`
```cpp
virtual float GetDOFLookAtDistance() const;
```
* **Specifiers:** Protected C++ virtual.
* **Parameters:** None.
* **Returns:** `MaxFocalDistance` when the trace misses, otherwise hit distance plus `MinFocalDistance`.
* **Behavior:** Traces forward from `location + forward * MinFocalDistance` to that start plus `forward * MaxFocalDistance`. It does not clamp a hit result to the configured interval, and `GetCameraView` does not call it.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnCameraZoomValueChanged` | `FZoomDelegate(CameraComponent, Value)` | Target value changes through `AddCameraZoom` or `SetCameraZoom`. The passed value is target FOV. |
| `OnFirstPersonZoomValueChanged` | `FZoomDelegate(CameraComponent, Value)` | Target value changes through `AddFirstPersonZoom` or `SetFirstPersonZoom`. The passed value is target first-person FOV. |

## Lifecycle & Usage Notes

The controller and baseline rotations are cached at `BeginPlay`; tilt requires local pawn-control rotation. `MaxCameraTilt`, cached DOF distance, and zoom interpolation-speed fields are not consumed by the reviewed implementation; the DOF switch/helper likewise is not integrated into view generation. Configure finite, nonzero ranges if using the conversion/getter helpers.

## Related
* [Camera System](limen-core-system-camera.md)
* [Quick Start](limen-core-quickstart-camera.md)
* [`ETiltFunction`](limen-core-api-e-tilt-function.md)