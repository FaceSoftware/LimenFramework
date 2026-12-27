# Player Control

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Entry Point** | `ALimenPlayerControllerBase` |
 **Dependencies** | `Core`, `Engine`, `LimenCore` (log macros) |

## Overview & Problem Solved

The base player controller centralizes things every project otherwise rewrites:

* switching between game, game-and-UI and UI-only input, while remembering the current mode;
* requesting pause and unpause through delegates, so whoever asks does not decide the policy;
* building HUD widgets when the HUD is created and rebuilding them when the pawn or player state changes;
* a callback when a view-target blend finishes;
* line-of-sight and field-of-view queries;
* yaw and pitch sensitivity multipliers.

It does **not** pause the game itself, and it does not set up input bindings or mapping contexts.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenPlayerControllerBase`](limen-game-framework-api-limen-player-controller-base.md) | Coordinates input mode, pause requests, HUD refresh, look sensitivity and visibility queries. |
 `ELimenInputMode` | `Undefined`, `Game`, `UI`, `UIOnly`. Plain C++ enum, not exposed to reflection. |
 `EPauseReason` | `Undefined`, `PauseMenu`, `GameMenu`, `Notification`, `Other`. |
 `OnPauseRequested` | Native multicast: `(ALimenPlayerControllerBase*, const EPauseReason)`. |
 `OnUnPauseRequested` | Native multicast: `(ALimenPlayerControllerBase*)`. |
 [`ALimenBaseHUD`](limen-game-framework-api-limen-base-hud.md) | Cached in `LimenBaseHUD`; see [HUD Widgets](limen-game-framework-system-hud-widgets.md). |

## Lifecycle & Data Flow

### Initialization

The constructor enables `bTickEvenWhenPaused`, sets the input mode to `Undefined` and both mouse multipliers to `1.0`.

`ClientSetHUD_Implementation` calls the parent and caches the HUD as `ALimenBaseHUD`. If that succeeds and the world is not tearing down, it calls `UnbindWidgetDelegates()`, `UpdateWidgets(this, GetPawn())` and `BindWidgetDelegates()`, in that order.

`PostInitializeComponents` only calls the parent implementation.

### Runtime Execution

**Pawn changes (`SetPawn`)**

1. `Super::SetPawn`.
2. `UnbindWidgetDelegates()`, always, before the HUD rebuilds its widgets.
3. If there was a previous pawn: `UnbindPawnDelegates(PrevPawn)`.
4. If there is a new pawn: `BindPawnDelegates(InPawn)`.
5. If the world is not tearing down and the HUD is valid: `LimenBaseHUD->UpdateWidgets(this, InPawn)`.
6. If there is a new pawn or the HUD is valid: `BindWidgetDelegates()`.

Widget delegates are bound after the widgets are recreated. `BindWidgetDelegates` also runs when there is a pawn but no HUD (for example a remote player on a server), and `UnbindWidgetDelegates` can run without an earlier bind. Overrides must handle missing widgets.

**Player state replication (`OnRep_PlayerState`)**

After `Super`, when the HUD is valid and the world is not tearing down, this calls `UnbindWidgetDelegates`, `UpdateWidgets` and `BindWidgetDelegates`.

**Input modes**

 Function | Flushes Keys | Unreal Input Mode | Mouse Cursor | Stored Mode |
 :--- | :--- | :--- | :--- | :--- |
 `SetGameInput` | Yes | `FInputModeGameOnly` | Hidden | `Game` |
 `SetUIInput` | No | `FInputModeGameAndUI`, cursor stays visible during capture | Shown | `UI` |
 `SetUIOnlyInput(bShowMouse)` | Yes | `FInputModeUIOnly` | `bShowMouse` (default `true`) | `UIOnly` |

`SetUIInput` deliberately skips the flush, because flushing would make it behave like UI-only input. Each function logs to `LogLimenCore`.

`SetInputMode(ELimenInputMode)` dispatches to these functions. Passing `Undefined` hits `checkNoEntry()`.

`SetInputMode(const FInputModeDataBase&)` only forwards to the engine and leaves the stored Limen mode unchanged. Subclasses can update the stored value with the protected `SetCurrentInputMode`. `GetInputMode()` returns it.

**Pause requests**

* `RequestPause(Reason)` does nothing if the world is already paused; otherwise it broadcasts `OnPauseRequested`.
* `RequestUnPause()` does nothing if the world is not paused; otherwise it broadcasts `OnUnPauseRequested`.
* `ToggleRequestPause(Reason)` picks one of the two based on `IsPaused()`.

Nothing in this module binds these delegates, so your code must apply the pause. Pausing through `APlayerController::SetPause` on the server routes to `ALimenGameModeBase`, which broadcasts `OnGamePauseStateChanged`.

**View targets**

`SetViewTargetWithBlend` first clears any pending blend timer, then calls the parent. With a blend time of about zero it calls `BlendViewTargetSet` immediately; otherwise it starts a timer for `BlendTime` that calls it.

The timer holds the target weakly and is bound to the controller's lifetime. A newer call cancels the previous notification, and the hook is skipped if the target no longer exists when the timer fires.

**Look input**

`AddYawInput` and `AddPitchInput` scale the value by the yaw or pitch multiplier before passing it to the engine. Both default to `1.0` and are read and written with `GetMouseYawMultiplier`, `SetMouseYawMultiplier`, `GetMousePitchMultiplier` and `SetMousePitchMultiplier` (all `BlueprintCallable`, category `Limen|Controller`). Values are stored as given, without clamping, and are neither replicated nor saved.

**Visibility queries**

Both functions first reject points behind the view or outside a cone of half the camera FOV angle.

* `CanSeeLocation` then traces `ECC_Visibility` to the point, ignoring the controlled pawn. Any blocking hit returns `false`.
* `CanSeeActor` returns `false` for an invalid actor. Otherwise it uses the actor's location for the cone test, then `LineOfSightTo(OtherActor)`.

**Static lookup**

`GetLimenPlayerControllerBase(Caller, PlayerIndex)` iterates Limen controllers in the caller's world and returns the one at that position, or `nullptr`.

### Teardown

Pawn delegates are unbound when `SetPawn` replaces or clears the pawn. HUD refresh is skipped while the world is tearing down.

## Decoupling & Extension Points

 Virtual | Base Behavior | Override To |
 :--- | :--- | :--- |
 `BindPawnDelegates` / `UnbindPawnDelegates` | Only assert that the pawn is non-null. | Observe the current pawn. |
 `BindWidgetDelegates` / `UnbindWidgetDelegates` | Empty. | Connect HUD widgets to the controller. Null-check the widgets. |
 `BlendViewTargetSet` | Empty. | React to the end of a camera blend. |
 `SetGameInput`, `SetUIInput` | Described above. | Add mapping-context changes. |

## Limitations & Edge Cases

* The controller only refreshes the HUD from `ClientSetHUD_Implementation`, `SetPawn` and `OnRep_PlayerState`. For other state changes, call `UpdateWidgets` on the HUD yourself.
* The multipliers apply to all yaw and pitch input routed through `AddYawInput` and `AddPitchInput`, not only mouse input.
* The view-target timer uses the world timer manager, so completion is delayed while the game is paused.
* `GetLimenPlayerControllerBase` counts only Limen controllers, in actor iteration order. On a server that includes remote players' controllers, so the index is not a stable player ID.
* The field-of-view test applies one angle in all directions, so it does not match the screen rectangle.

## Related

* [Quick Start: Player Control](limen-game-framework-quickstart-player-control.md)
* [HUD Widgets](limen-game-framework-system-hud-widgets.md)
* [Module Overview](limen-game-framework-overview.md)
