# ULimenDynamicLevelSequenceComponent

 | |
 :--- | :--- |
 **Module** | `LimenCinematics` |
 **Header** | `#include "Components/LimenDynamicLevelSequenceComponent.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenDynamicLevelSequenceComponent` adds on-demand Level Sequence playback to an actor. It stores a soft reference to the sequence asset, loads it synchronously when setting up the component, spawns and configures an `ALevelSequenceActor`, and exposes the resulting player for other gameplay code to inspect or control.

The component's lifetime is tied to activation and the owning actor's play lifecycle. It is auto-activated by default, but activation is eligible only when the base component says it should activate and the soft asset reference is non-null. Deactivation and `EndPlay` remove its playback bindings, stop playback, destroy the spawned sequence actor, and release the strong asset reference.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `LevelSequenceAsset` | `TSoftObjectPtr<ULevelSequence>` | Null unless configured | `EditAnywhere` | Soft reference to the sequence asset. A non-null soft reference permits activation; the asset is synchronously loaded during setup. |
 `PlaybackSettings` | `FMovieSceneSequencePlaybackSettings` | Engine-initialized settings | `EditAnywhere, BlueprintReadOnly, Category="Playback", meta=(ShowOnlyInnerProperties, ExposeOnSpawn)` | Applied to both the spawned sequence actor and its player during setup. |

The component also sets `bAutoActivate` to true and initializes its private `bIsPlaying` state to false in its constructor. The loaded asset is held strongly while active; the spawned sequence actor is tracked weakly.

## Functions

### `ULimenDynamicLevelSequenceComponent`

```cpp
ULimenDynamicLevelSequenceComponent();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Initializes the local playing flag to false and enables `bAutoActivate`.

### `EndPlay`

```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** C++ override
* **Parameters:** `EndPlayReason` — Unreal's reason for ending play; passed to the base implementation.
* **Returns:** None.
* **Behavior:** Calls `UnSetupComponent` to cancel queued playback and release sequence resources, then calls the base implementation.

### `Activate`

```cpp
virtual void Activate(bool bReset) override;
```
* **Specifiers:** C++ override
* **Parameters:** `bReset` — When true, existing setup is removed and recreated after base activation.
* **Returns:** None.
* **Behavior:** Returns without calling the base method unless the component has a game world that is not tearing down. It records `ShouldActivate()` before calling the base activation. A reset always tears down and sets up; otherwise setup runs only if the pre-activation `ShouldActivate()` result was true.

### `Deactivate`

```cpp
virtual void Deactivate() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Records whether `ShouldActivate()` is false before base deactivation. After calling the base method, it tears down the sequence when that pre-deactivation condition was true.

### `ShouldActivate`

```cpp
virtual bool ShouldActivate() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** False if the base component's `ShouldActivate()` is false; otherwise true only when `LevelSequenceAsset` is not null.
* **Behavior:** Adds the non-null soft asset requirement to the inherited activation decision. It does not synchronously load or validate the asset here.

### `PlaySequence`

```cpp
void PlaySequence();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Returns unless the component is active, has a world, and has a valid sequence player. Otherwise clears any pending play timer and schedules `PlaySequenceInternal` for the next world tick.

### `StopSequence`

```cpp
void StopSequence();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Clears a queued next-tick play if a world exists. It then returns if inactive or if the loaded asset/sequence actor is invalid. Otherwise it stops the player's playback and updates the local playing flag from the player's `IsPlaying()` result.

### `IsPlaying`

```cpp
bool IsPlaying() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** None.
* **Returns:** The component's local playback-state flag.
* **Behavior:** Reads the flag updated by sequence events and playback/stop operations; it does not query the player directly.

### `GetSequencePlayer`

```cpp
ULevelSequencePlayer* GetSequencePlayer() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** None.
* **Returns:** The player from the tracked sequence actor when that weak reference is valid; otherwise `nullptr`.
* **Behavior:** Provides access to the current player's API without transferring ownership.

### `SequencePlay`

```cpp
virtual void SequencePlay();
```
* **Specifiers:** `UFUNCTION()`; protected virtual callback
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets the component's local playback flag to true. Bound to the sequence player's `OnPlay` event during setup.

### `SequencePlayReverse`

```cpp
virtual void SequencePlayReverse();
```
* **Specifiers:** `UFUNCTION()`; protected virtual callback
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets the local playback flag to true. Bound to the player's `OnPlayReverse` event.

### `SequenceStop`

```cpp
virtual void SequenceStop();
```
* **Specifiers:** `UFUNCTION()`; protected virtual callback
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets the local playback flag to false. Bound to the player's `OnStop` event.

### `SequencePause`

```cpp
virtual void SequencePause();
```
* **Specifiers:** `UFUNCTION()`; protected virtual callback
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets the local playback flag to false. Bound to the player's `OnPause` event.

### `SequenceFinished`

```cpp
virtual void SequenceFinished();
```
* **Specifiers:** `UFUNCTION()`; protected virtual callback
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets the local playback flag to false. Bound to the player's `OnFinished` event.

### `SetupComponent`

```cpp
void SetupComponent();
```
* **Specifiers:** Private C++ helper
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Returns if there is no world, the world is tearing down, or the soft reference is null. It synchronously loads the asset and retains a valid result strongly, spawns a sequence actor, and tears down if the actor or its player is unavailable. On success it applies playback settings, assigns the asset, initializes the player, and binds play, reverse-play, stop, pause, and finished events to the component's callbacks.

### `UnSetupComponent`

```cpp
void UnSetupComponent();
```
* **Specifiers:** Private C++ helper
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Clears pending playback when the world exists, resets the local playing flag, removes all five player-event bindings when possible, stops the player, destroys the tracked sequence actor, and releases actor/asset references.

### `PlaySequenceInternal`

```cpp
void PlaySequenceInternal();
```
* **Specifiers:** Private C++ helper
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Returns unless the component remains active and a sequence player is available. Otherwise calls `Play()` and updates the local playing flag from the player state.

## Lifecycle & Usage Notes

- Assign a non-null `LevelSequenceAsset` for activation. A non-null soft reference does not guarantee that the asset can load; setup returns with no playback object if synchronous loading fails.
- The actor is spawned in the component's world during activation. Activation deliberately does nothing in non-game worlds or during teardown, and `EndPlay` always releases setup.
- `PlaySequence` queues playback for the next tick rather than starting in the same call. `StopSequence` clears that queued request before stopping a valid player.
- `IsPlaying` reflects the component's event-maintained flag. Use `GetSequencePlayer()` when code needs the underlying player's state or controls.
- The component does not expose a public reverse-play method; the protected reverse-play callback only tracks the player's `OnPlayReverse` event.

## Related
* [Dynamic Level Sequence](limen-cinematics-system-dynamic-level-sequence.md)
* [Dynamic Level Sequence Quick Start](limen-cinematics-quickstart-dynamic-level-sequence.md)