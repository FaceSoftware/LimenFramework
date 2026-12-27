# Pause-Aware Audio

 | |
 :--- | :--- |
 **Module** | `LimenFMOD` |
 **Entry Point** | `ULimenFMODAudioComponent` (or the `ALimenFMODAmbientSound` actor) |
 **Dependencies** | `FMODStudio`, `Engine`, `LimenGameFramework` (private, from the `LimenCore` plugin) |

## Overview & Problem Solved

FMOD event instances are driven by FMOD Studio rather than by Unreal actors, so gameplay has to tell them when the game is paused. This system subscribes an FMOD audio component to the Limen game mode's pause notification and calls `SetPaused` on it. Gameplay code that pauses the game does not have to find and pause each emitter.

Use it for world sounds that should freeze with gameplay, such as machinery, ambience or dialogue. For sounds that must keep playing in a pause menu, call `SetPausePlaybackWithWorld(false)` or use a plain `UFMODAudioComponent`.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 `ULimenFMODAudioComponent` | Subclass of `UFMODAudioComponent`. Binds to the pause delegate and applies the pause state. Blueprint spawnable. |
 `ALimenFMODAmbientSound` | Subclass of `AFMODAmbientSound` whose `FMODAudioComponent0` subobject is replaced with a `ULimenFMODAudioComponent`. |
 [`ALimenGameModeBase`](limen-game-framework-api-limen-game-mode-base.md) | External publisher of `OnGamePauseStateChanged`. |

The component depends on the game mode only through that delegate. It does not reference the player controller, menus or the reason for the pause.

### Configuration

 Member | Default | Access | Effect |
 :--- | :--- | :--- | :--- |
 `bPausePlaybackWithWorld` | `true` | Protected, `EditAnywhere` | Whether pause changes are applied to this component. |
 `SetPausePlaybackWithWorld(bool)` | — | Public, `BlueprintCallable` | Writes the flag. It does not change the current playback state. |
 `bAutoActivate` | `false` | Inherited | Set to `false` by the component constructor. |

<!-- TODO: verify whether AFMODAmbientSound overrides bAutoActivate on its audio component after the subobject is constructed; the FMODStudio source is outside this module -->

## Lifecycle & Data Flow

1. **Initialization**
   * The constructor enables pause following and disables auto-activation.
   * `BeginPlay` calls `Super::BeginPlay`. If `GetOwner()->HasAuthority()` is true and the world's authoritative game mode is an `ALimenGameModeBase`, it binds `GamePausedStateChanged` with `AddUniqueDynamic`.
2. **Runtime Execution**
   * `ALimenGameModeBase` broadcasts `true` after a successful `SetPause` and `false` after a successful `ClearPause`.
   * The handler calls `SetPaused(bIsPaused)` if `bPausePlaybackWithWorld` is true, and otherwise does nothing.
   * Playback itself (`SetEvent`, `Play`, `Stop`, parameters) is the inherited `UFMODAudioComponent` behavior.
3. **Teardown**
   * `EndPlay` performs the same authority and game mode checks, removes the delegate binding, then calls `Super::EndPlay`.

## Decoupling & Extension Points

* **Subclassing:** `ULimenFMODAudioComponent` overrides `BeginPlay` and `EndPlay`, and subclasses can override them again. Call `Super` to keep the binding. `ULimenFMODStepAudioComponent` in the [Footstep Audio](limen-fmod-system-footstep-audio.md) system is such a subclass.
* **Opting out:** toggle `bPausePlaybackWithWorld` per instance or at runtime.
* **Pause handler:** `GamePausedStateChanged` is private and not virtual, so its reaction cannot be overridden. For a different reaction, disable pause following and bind your own handler to `OnGamePauseStateChanged`.
* **Other actors:** to give another `AFMODAmbientSound` subclass the same behavior, override the `FMODAudioComponent0` default subobject class in its constructor, or derive from `ALimenFMODAmbientSound`.

## Limitations & Edge Cases

* **Requires `ALimenGameModeBase`.** With any other game mode, or none, the component plays normally and never follows pause. Nothing is logged.
* **Server and standalone only.** `GetAuthGameMode` returns null on network clients, so components on remote clients are not paused by this system. A listen server's own instances are.
* **No initial synchronization.** A component that begins play while the game is already paused is not paused until the next pause change. The module also does not re-apply the pause state when `Play` is called.
* **Disabling during a pause.** If you call `SetPausePlaybackWithWorld(false)` while the component is paused, the later unpause is ignored and it stays paused. Call `SetPaused(false)` yourself.
* **Manual pauses are overridden.** The handler writes the game's state directly. A component you paused yourself resumes when the game unpauses.

## Related

* [Quick Start: Pause-Aware Audio](limen-fmod-quickstart-pause-aware-audio.md)
* [Module Overview](limen-fmod-module-overview.md)
