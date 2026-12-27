# Camera

 | |
 :--- | :--- |
 **Module** | `LimenCore` |
 **Entry Point** | `ULimenCameraComponent` |
 **Dependencies** | `LimenCore`, `Core`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

`ULimenCameraComponent` extends `UCameraComponent` for player cameras. It adds yaw-driven roll tilt, rotation smoothing (inertia), and target FOV bookkeeping for zoom. It also declares depth-of-field (DOF) settings.

<warning>
Zoom only updates a target value that the component never applies, and dynamic DOF is not wired into the view. See Limitations.
</warning>

Use a plain `UCameraComponent` if you need none of the tilt or inertia behavior.

## Architecture & Key Components

All work happens in the `GetCameraView()` override. There is no custom tick. Configuration properties are protected, so set them in the Details panel or a subclass.

 Type | Role |
 :--- | :--- |
 `ULimenCameraComponent` | Camera with tilt, inertia, and zoom targets. |
 `ETiltFunction` | `Linear` (constant rate) or `EaseIn` (proportional interpolation). |
 `FZoomDelegate` | Carries the component and the new target FOV. |

Key defaults:

 Setting | Default |
 :--- | :--- |
 `bUsePawnControlRotation` | `false` |
 `bEnableTilt`, `bInvertTilt` | `true`, `true` |
 `TiltFunction` | `EaseIn` |
 `TiltStrength`, `MaxCameraTilt`, `CameraTiltRecoverSpeed` | `1`, `20`, `30` |
 `bEnableRotationInertia`, `InterpolationSpeed` | `false`, `10` |
 `bEnableZoom` | Not initialized in the constructor (zero-initialized to `false`) |
 `CameraZoomRange`, `FirstPersonZoomRange` | Not configured |
 `ZoomMultiplier` | `0.1` |
 `bEnableDynamicDOF` | `false` |
 `MinFocalDistance`, `MaxFocalDistance` | `0`, `100000` |
 `ViewPointTraceChannel` | `ECC_Camera` |

## Lifecycle & Data Flow

1. **Initialization:** `BeginPlay()` captures the current FOV values as the zoom targets, copies `bEnableTilt` into the runtime tilt flag, and selects the tilt curve.
2. **Runtime Execution:**
    * `GetCameraView()` calls `Super`, then rebuilds the view description from the component.
    * Tilt and inertia run only if `bUsePawnControlRotation` is `true` and the owner is an `APawn` with a local player controller.
    * Inertia interpolates from the previous camera rotation to the pawn view rotation with `RInterpTo`.
    * Tilt takes the yaw change since the previous view, wraps it to the -180 to 180 range, inverts it if requested, multiplies by `TiltStrength`, interpolates toward it, and writes the result to roll.
    * `AddCameraZoom(Amount)` changes the target by `Amount * ZoomMultiplier` degrees, clamps it to `CameraZoomRange`, and broadcasts `OnCameraZoomValueChanged` if it changed.
    * `SetCameraZoom(Amount)` sets the target to `Amount * UpperBound`, with no clamp, and broadcasts on change.
    * The first-person variants do the same with the first-person range and `OnFirstPersonZoomValueChanged`.
    * The view FOV is always the component's `FieldOfView`, not the zoom target.
3. **Teardown:** None.

## Decoupling & Extension Points

* `OnCameraZoomValueChanged` and `OnFirstPersonZoomValueChanged` let you apply or animate the zoom.
* `AddCameraZoom`, `SetCameraZoom`, `AddFirstPersonZoom`, `SetFirstPersonZoom`, and `GetDOFLookAtDistance` (protected) are virtual.
* `SetTiltEnabled`, `SetCameraRotationInertiaEnabled`, and `SetDynamicDOFEnabled` are inline C++ setters.
* Blueprint can call `AddCameraZoom`, `AddFirstPersonZoom`, `GetCameraZoomRange`, `GetCurrentCameraZoom`, and `GetCurrentFirstPersonZoom`. The `Set...Zoom` and FOV conversion functions are C++ only.

## Limitations & Edge Cases

**Zoom**

* The zoom targets are never written to `FieldOfView` or `FirstPersonFieldOfView`. The interpolation speed properties are unused. Apply the value yourself.
* `bEnableZoom` is off by default, so all zoom mutators return immediately.
* Configure both bounds of a range before using zoom functions or getters for it. <!-- TODO: verify that default FFloatRange bounds are open, which would assert on GetLowerBoundValue/GetUpperBoundValue -->
* Units are inconsistent. `Set...Zoom` takes a fraction of the upper bound. `GetCurrent...Zoom` returns the position of the applied FOV normalized between the lower and upper bounds. A value from the getter cannot be passed back to the setter.
* `CameraZoomToFOV` and `CameraFOVToZoom` (and first-person variants) multiply or divide by the upper bound only. A zero upper bound divides by zero, and equal bounds do so in the getters.

**Tilt and inertia**

* Both need `bUsePawnControlRotation = true`, which the constructor sets to `false`.
* `MaxCameraTilt` is never used, so tilt is not clamped.
* The tilt input is the yaw change per view update, so the angle depends on frame rate.
* `SetTiltEnabled()` before `BeginPlay` is overwritten. Enabling tilt and evaluating the view before `BeginPlay` would call an unset function.
* `TiltFunction` is bound only in `BeginPlay`.
* The previous rotations are zero-initialized, so the first frame can swing from zero rotation.

**Depth of field**

* `bEnableDynamicDOF` and `InterpSpeed` are never read. `GetDOFLookAtDistance()` has no caller.
* If a subclass calls it: a miss returns `MaxFocalDistance`, and a hit returns the hit distance plus `MinFocalDistance`, which can exceed the maximum. The query parameters do not ignore the owner.

**Other**

* The override repeats work already done by `Super::GetCameraView()`, including the XR camera handling and overscan application. <!-- TODO: verify whether overscan or XR handling is visibly applied twice -->
* The component is for local presentation only. Nothing is replicated.

## Related

* [Quick Start: Camera](limen-core-quickstart-camera.md)
* [Module Overview](limen-core-module-overview.md)
