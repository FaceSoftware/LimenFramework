# ULimenFMODAudioComponent

 | |
 :--- | :--- |
 **Module** | `LimenFMOD` |
 **Header** | `#include "Components/LimenFMODAudioComponent.h"` |
 **Inherits** | `UFMODAudioComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenFMODAudioComponent` extends the FMOD Studio audio component with optional synchronization to the pause state emitted by `ALimenGameModeBase`. Add it to an actor when that actor's FMOD playback should pause and resume with the Limen game pause state. `ALimenFMODAmbientSound` uses this component in place of its default FMOD audio component.

The component subscribes only on the authority and only when its world has an authoritative `ALimenGameModeBase`. It does not own the game pause state or provide a general world-pause service; it forwards pause notifications to the inherited FMOD `SetPaused` method when configured to do so.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `bPausePlaybackWithWorld` | `bool` | `true` | `EditAnywhere` | Controls whether callbacks from the Limen game mode are applied to this component's FMOD playback. The setter changes this flag only; it does not immediately synchronize the current pause state. |

## Functions

### `ULimenFMODAudioComponent`
```cpp
ULimenFMODAudioComponent();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets `bPausePlaybackWithWorld` to `true` and disables inherited automatic activation (`bAutoActivate = false`).

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the FMOD component's `BeginPlay`, then checks whether the owner has authority. On authority, it looks up the world's `ALimenGameModeBase` and, if present, registers `GamePausedStateChanged` with `OnGamePauseStateChanged` using `AddUniqueDynamic`. It does not query or apply an already-active pause state during registration.

### `EndPlay`
```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `EndPlayReason` — Unreal's reason for ending play; forwarded to the base implementation.
* **Returns:** Nothing.
* **Behavior:** On authority, looks up the current authoritative `ALimenGameModeBase` and removes this component's pause callback if the game mode exists. It then calls the base component's `EndPlay`.

### `SetPausePlaybackWithWorld`
```cpp
void SetPausePlaybackWithWorld(const bool bPause);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`.
* **Parameters:** `bPause` — Whether future pause-state notifications should pause this component.
* **Returns:** Nothing.
* **Behavior:** Assigns `bPausePlaybackWithWorld`. It does not call `SetPaused` or change the current FMOD playback state by itself.

### `GamePausedStateChanged`
```cpp
void GamePausedStateChanged(const bool bIsPaused);
```
* **Specifiers:** Private `UFUNCTION()` callback.
* **Parameters:** `bIsPaused` — The pause state reported by the game mode.
* **Returns:** Nothing.
* **Behavior:** If `bPausePlaybackWithWorld` is true, forwards the value to the inherited FMOD `SetPaused` method. If false, ignores the notification.

## Lifecycle & Usage Notes

- The component binds during `BeginPlay` and removes its binding during `EndPlay`; a non-authority instance or a world without `ALimenGameModeBase` gets no binding.
- The constructor disables automatic activation. Activate or start the inherited FMOD component as appropriate for the owning actor.
- Changing the flag through `SetPausePlaybackWithWorld` affects future game-mode notifications. Re-enabling it while the game is already paused does not itself pause playback until a notification is received.
- No delegates are declared by this class. Its pause input is the game mode's `OnGamePauseStateChanged` delegate.

## Related
* [Pause-Aware Audio](limen-fmod-system-pause-aware-audio.md)
* [Quick Start: Pause-Aware Audio](limen-fmod-quickstart-pause-aware-audio.md)
* [`ALimenFMODAmbientSound`](limen-fmod-api-alimen-fmod-ambient-sound.md)