# Cinematic View Target

 | |
 :--- | :--- |
 **Module** | `LimenCinematics` |
 **Entry Point** | `ALimenCinematicActor` |
 **Dependencies** | `Engine`, `LimenCore` (`ALimenGameplayActor`); `LimenWidgets` (private, include only) |

## Overview & Problem Solved

Switching a player to a cinematic camera takes several coordinated steps: remember the current view target, blend to the new one, block player control, and undo all of it even if the sequence is interrupted or the camera is destroyed. `ALimenCinematicActor` wraps these steps behind `StartCinematic()`, `StopCinematic()`, and `CancelCinematic()`.

Use it when gameplay code drives the camera (inspection views, mini-game cameras, scripted look-ats). If the camera work is authored in a Level Sequence, use the [Level Sequence Trigger](limen-cinematics-system-level-sequence-trigger.md) or [Dynamic Level Sequence](limen-cinematics-system-dynamic-level-sequence.md) instead. This actor neither creates nor plays sequences.

## Architecture & Key Components

The system is a single abstract, Blueprintable actor. You always subclass it.

 Type | Role |
 :--- | :--- |
 [`ALimenCinematicActor`](limen-cinematics-api-a-limen-cinematic-actor.md) | Owns the cameras, the transition settings, the saved view target, and the transition timer. |
 `USceneComponent` (`RootComponent`) | Root of the actor. |
 `UCameraComponent` (`MainCamera`) | Optional default camera attached to the root. |
 `APlayerController` | Passed to `StartCinematic`. Its view target and cinematic mode are changed. |
 `FViewTargetTransitionParams` | Separate blend settings for entering and leaving. |

### Configuration

 Member | Default | Effect |
 :--- | :--- | :--- |
 `ViewTargetInTransitionParams` | `VTBlend_EaseIn`, `BlendExp` 1, `BlendTime` 0, `bLockOutgoing` false | Blend used by `StartCinematic`. |
 `ViewTargetOutTransitionParams` | Same as above | Blend used by `StopCinematic`. |
 `bOverrideCamerasPostProcessSettings` | `false` | Enables the post-process override at `BeginPlay` and in `SetPostProcessSettings`. |
 `CinematicCamerasPostProcessSettings` | Engine defaults | Settings copied to the cameras when the override is enabled. |

`MainCamera` is created with `CreateOptionalDefaultSubobject`, so a C++ subclass can suppress it:

```cpp
AMyCinematicCamera::AMyCinematicCamera(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.DoNotCreateDefaultSubobject(ALimenCinematicActor::MainCameraComponentName))
{
}
```

If you do this, add your own camera component.

## Lifecycle & Data Flow

### Initialization

1. The constructor disables ticking, sets both transitions to an instant cut, and creates the root and `MainCamera`.
2. `BeginPlay()` does nothing further unless `bOverrideCamerasPostProcessSettings` is set. In that case it collects the actor's own camera components (child actors are excluded), copies `CinematicCamerasPostProcessSettings` to each, and sets `PostProcessBlendWeight` to 1.
3. `SetPostProcessSettings()` stores the new value. If the override flag is set and the actor has begun play, it collects the cameras again and applies the value immediately.

### Start

`StartCinematic(APlayerController*)` returns silently if a cinematic is already active, the controller is invalid, or there is no world. Otherwise it:

1. Stores the controller and its current view target (both as weak pointers). A previously saved target that is still valid is kept instead of being overwritten.
2. Calls `SetCinematicMode(true, true, true)` on the controller, which makes it ignore move and look input. <!-- TODO: verify whether this engine overload also hides the pawn or HUD. -->
3. Calls `SetViewTarget(this, ViewTargetInTransitionParams)`.
4. Marks the cinematic as playing.
5. Completes the entry immediately if `BlendTime <= 0`, or after a `BlendTime` timer otherwise.

Completing the entry calls `OnViewTargetSetToSelf()`, which disables input on the controller's pawn, and then the Blueprint event `CinematicStart`. Both therefore run **after** the blend finishes.

### Stop

`StopCinematic()` does nothing when idle. If the controller is gone, it falls through to `CancelCinematic()`. Otherwise it:

1. Clears the transition timer, which also cancels a pending entry.
2. Calls `SetViewTarget` with the saved target and `ViewTargetOutTransitionParams`.
3. Restores immediately if `BlendTime <= 0`, or after a `BlendTime` timer otherwise.

`IsCinematicPlaying()` stays `true` during the exit blend.

### Cancel

`CancelCinematic()` clears the timer. If a cinematic is active, it cuts back to the saved view target without a blend, marks the cinematic as stopped, and runs `OnViewTargetRestored()` immediately.

### Restore

`OnViewTargetRestored()` re-enables input on the controller's current pawn, calls `SetCinematicMode(false, true, true)`, and resets the saved view target and controller.

### Teardown

`EndPlay()` calls `CancelCinematic()` before `Super::EndPlay()`. Destroying the actor mid-cinematic therefore returns the view and control, and no delayed start fires afterwards.

## Decoupling & Extension Points

 Hook | Kind | When it runs |
 :--- | :--- | :--- |
 `StartCinematic`, `StopCinematic`, `CancelCinematic` | C++ `virtual` | On request. Call `Super`. |
 `OnViewTargetSetToSelf()` | C++ `virtual` | Entry blend complete. `Super` disables pawn input. |
 `OnViewTargetRestored()` | C++ `virtual` | Exit complete or cancelled. `Super` restores input and clears saved state. |
 `CinematicStart` | `BlueprintImplementableEvent` | Immediately after `OnViewTargetSetToSelf()`. |

There are no delegates and no Blueprint "cinematic ended" event. To notify other systems of the end, override `OnViewTargetRestored()`.

The start, stop, and cancel functions are not `UFUNCTION`s. To drive the actor from Blueprint, expose your own `BlueprintCallable` wrappers in a C++ subclass.

## Limitations & Edge Cases

- **One cinematic per player.** Nothing coordinates multiple cinematic actors. If actor B starts while actor A is active, stopping B returns the view to A but also re-enables pawn input and turns cinematic mode off.
- **Unconditional restore.** Restoring enables pawn input and disables cinematic mode even if another system had disabled or enabled them before the cinematic.
- **Pawn swaps.** The pawn is looked up again on restore. If possession changes mid-cinematic, the new pawn is enabled and the old pawn is left as it was.
- **No restart during exit.** `StartCinematic` is ignored until the exit blend finishes.
- **Repeated stop.** Calling `StopCinematic()` again during the exit blend restarts the blend and its timer.
- **Stopping during entry.** `OnViewTargetSetToSelf()` and `CinematicStart` never run, but the restore path still runs.
- **Destroyed original target.** The saved target is weak. If it has been destroyed, `SetViewTarget` receives `nullptr` and the engine's fallback applies.
- **Negative blend times.** Both `StartCinematic` and `StopCinematic` treat any `BlendTime <= 0` as instant for the completion step. The parameters are still passed to `SetViewTarget` unchanged.
- **Post-process override is one-way.** Clearing `bOverrideCamerasPostProcessSettings` at runtime does not restore a camera's earlier settings. Setting it at runtime has no effect until `SetPostProcessSettings()` is called.
- **Local only.** The class contains no RPCs or replicated state of its own. Call it where the target player's view is controlled, normally on the owning client.

## Related

* [Quick Start: Cinematic View Target](limen-cinematics-quickstart-cinematic-view-target.md)
* [`ALimenCinematicActor` API Reference](limen-cinematics-api-a-limen-cinematic-actor.md)
* [Module Overview](limen-cinematics-overview.md)
