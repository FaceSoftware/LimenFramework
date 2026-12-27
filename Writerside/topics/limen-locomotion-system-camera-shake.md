# Camera Shake

 | |
 :--- | :--- |
 **Module** | `LimenLocomotion` |
 **Entry Point** | `ULimenCameraShakeComponent` |
 **Dependencies** | `Engine`, `EngineCameras`, `LimenCore` |

## Overview & Problem Solved

`ULimenCameraShakeComponent` runs one camera shake for its owning pawn and changes the shake's strength with the pawn's speed. It gives a continuous sense of movement, such as head bob or sprint shake, without restarting shakes from gameplay code.

For one-off shakes such as explosions or landings, use the engine's camera shake functions directly.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenCameraShakeComponent`](limen-locomotion-api-ulimen-camera-shake-component.md) | `UCameraShakeSourceComponent` subclass that starts, rescales and stops the shake. |
 `CameraShake` | Inherited property: the `UCameraShakeBase` class to run. |
 `SlowestSpeedScale` | [`FPair`](limen-core-api-pair.md) from `LimenCore`. `B` is the minimum shake scale. |
 `FastestSpeedScale` | `FPair`. `A` is the reference speed and `B` is the maximum shake scale. |

The component reads velocity from any `UPawnMovementComponent` on its owner. It has no dependency on `ULimenMovementComponent`.

## Lifecycle & Data Flow

### Initialization

The constructor enables ticking at a `1/64` s interval (not while paused), enables auto-activation and clears `CameraShake`.

`SlowestSpeedScale` and `FastestSpeedScale` are `EditAnywhere`. The constructor does not set them, so they start with the `FPair` type's own defaults.
<!-- TODO: verify the default values of FPair; it is declared in LimenCore, outside this module -->

`BeginPlay`:

1. Calls `Super`.
2. Finds the owner's `UPawnMovementComponent` and keeps a pointer to its `Velocity`, or `nullptr` if there is none. The lookup happens only here.
3. Calls `Activate(true)` if the component is active, otherwise `Deactivate()`.

Auto-activation can also call `Activate` before `BeginPlay`.

### Runtime Execution

**Activate**

1. Casts the owner to `APawn` and its controller to `APlayerController`. Either cast may fail safely.
2. If there is a player controller with a camera manager, stops and destroys any previous instance, then calls `StartCameraShakeFromSource` with `CameraShake`, scale `1` and `CameraLocal` space.
3. Sets the cached speed to `-1` to force a scale update, and calls `Super::Activate`.

Without a player controller no shake starts, but the component still becomes active. Calling `Activate` while a shake is running restarts it.

**Tick**

When the speed differs from the cached speed and a shake instance exists:

```cpp
// Only when FastestSpeedScale.A > KINDA_SMALL_NUMBER
NewScale = Speed * FastestSpeedScale.B / FastestSpeedScale.A;
// Capped at FastestSpeedScale.B, otherwise raised to SlowestSpeedScale.B.
```

The result is written to the instance's `ShakeScale`. The mapping is a straight line through zero defined by `FastestSpeedScale`, with a lower limit. It is not an interpolation between two points, and `SlowestSpeedScale.A` is never read. A standing pawn gets `SlowestSpeedScale.B`. Without a valid `FastestSpeedScale.A`, the shake keeps the scale `1` it started with.

For example, with `FastestSpeedScale = (800, 1.0)` and `SlowestSpeedScale.B = 0.2`:

 Speed | Scale |
 :--- | :--- |
 `0` | `0.2` |
 `100` | `0.2` |
 `400` | `0.5` |
 `800` and above | `1.0` |

Speed is the full 3D velocity length, so falling strengthens the shake.

**Deactivate**

If the instance exists and is still active, stops it immediately on the current player controller's camera manager (if any), begins destroying it and clears the pointer. It then calls `Super::Deactivate`.

### Teardown

The component does not override `EndPlay`. Stopping the shake relies on `Deactivate` being called.

## Decoupling & Extension Points

 Extension Point | Purpose |
 :--- | :--- |
 `CameraShake` | Swap the shake asset in defaults. |
 `Activate`, `Deactivate` | Virtual. Toggle from gameplay code or a settings option. |
 `SlowestSpeedScale`, `FastestSpeedScale` | Protected. Set in defaults or from a subclass. |
 `GetSpeed` | Protected, not virtual. Returns the current speed, or unset without a velocity pointer. |
 `TickComponent` | Override to use a different speed curve. Calling `Super` still applies the built-in scale. |

The component caches the shake's root pattern as Perlin noise or wave oscillator, but does not use either.

## Limitations & Edge Cases

* **Unconfigured reference speed disables scaling.** With `FastestSpeedScale.A` at or below `KINDA_SMALL_NUMBER`, the shake runs at constant scale `1`, and nothing is logged.
* **The owner must be a pawn for a shake to start.** On any other actor the component activates but plays nothing.
* **No movement component means no scaling.** The shake still starts for a player-controlled pawn and stays at scale `1`.
* **Late possession.** If the controller arrives after `BeginPlay`, which is common on network clients and placed pawns, no shake starts until `Activate` is called again.
* **Controller changes are not observed.** After unpossession, `Deactivate` cannot reach the old camera manager to stop the shake.
* **Finite shakes are not restarted.** Use a looping or infinite shake asset.
* **No local control check.** On a listen server, activation also starts a shake on the server's camera manager for a remote player.

<!-- TODO: verify that ConditionalBeginDestroy on a stopped shake instance is safe with the camera manager's shake pooling -->
<!-- TODO: verify that the inherited UCameraShakeSourceComponent auto-start settings do not start a second shake alongside this one -->

## Related

* [Quick Start: Camera Shake](limen-locomotion-quickstart-camera-shake.md)
* [Movement](limen-locomotion-system-movement.md)
* [Step Audio](limen-locomotion-system-step-audio.md)
* [Module Overview](limen-locomotion-overview.md)
