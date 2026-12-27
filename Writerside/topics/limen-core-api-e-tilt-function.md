# ETiltFunction

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Components/LimenCameraComponent.h"` |
| **Inherits** | `uint8` enum class |
| **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

`ETiltFunction` selects the tilt response curve configured on [`ULimenCameraComponent`](limen-core-api-limen-camera-component.md). It affects which interpolation function pointer the camera component installs at `BeginPlay`.

## Values

| Value | Meaning |
| :--- | :--- |
| `Linear` | Uses constant-rate interpolation toward the tilt target. |
| `EaseIn` | Uses `FInterpTo` for a smoother tilt response. |

## Lifecycle & Usage Notes

The component's constructor selects `EaseIn`, then binds the selected helper during `BeginPlay`. The tilt calculations use world delta time and `CameraTiltRecoverSpeed`.

## Related
* [Camera System](limen-core-system-camera.md)
* [Quick Start](limen-core-quickstart-camera.md)
* [`ULimenCameraComponent`](limen-core-api-limen-camera-component.md)