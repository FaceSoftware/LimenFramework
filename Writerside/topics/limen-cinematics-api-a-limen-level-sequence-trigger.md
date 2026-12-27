# ALimenLevelSequenceTrigger

 | |
 :--- | :--- |
 **Module** | `LimenCinematics` |
 **Header** | `#include "Actors/LimenLevelSequenceTrigger.h"` |
 **Inherits** | `ALimenGameplayActor`, `ILimenSaveObjectInterface` |
 **Reflection** | `UCLASS(Blueprintable)` |

## Purpose & Role

`ALimenLevelSequenceTrigger` is a collision-volume actor that starts a configured Level Sequence when an eligible actor overlaps it. It owns the trigger box and the active sequence player/actor references, applies playback settings, and broadcasts `OnTriggered` with the actor that activated it.

The trigger also implements `ILimenSaveObjectInterface`. Its `bWasTriggered` state is marked `SaveGame`; post-load handling can disable an already-consumed trigger and release its sequence resources. The trigger actor itself is not destroyed after playback: `bDestroyAfterFinish` controls unloading the sequence actor and player when playback finishes.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnTriggered` | `FLimenLevelSequenceTriggered` | Unbound multicast delegate | `BlueprintAssignable` | Broadcast with the overlapping actor after a valid, permitted activation has caused the sequence to be loaded and `PlaySequence` to be called. |
 `CollisionEnabledType` | `inline static ECollisionEnabled::Type` | `ECollisionEnabled::QueryAndPhysics` | Protected C++ static | Collision mode applied when the trigger is enabled. |
 `CollisionDisabledType` | `inline static ECollisionEnabled::Type` | `ECollisionEnabled::NoCollision` | Protected C++ static | Collision mode applied when the trigger is disabled. |
 `TriggerBox` | `TObjectPtr<UBoxComponent>` | Default subobject named `TriggerBox` and root component | `EditAnywhere` | Volume that receives begin-overlap events. The constructor initially enables collision; `BeginPlay` applies the configured enabled state. |
 `UniqueId` | `FName` | A new GUID string when initially `NAME_None` | `EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger"` | Deterministic save identifier returned by `GetUniqueDeterministicId`. Keep this identifier stable for the same trigger across saved-game use. |
 `ActorsAllowedToTrigger` | `TArray<TSubclassOf<AActor>>` | Empty | `EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger"` | Empty allows any non-null overlapping actor. Otherwise, the overlap handler accepts only when the actor's exact runtime class is contained in the array. |
 `LevelSequenceToPlay` | `TObjectPtr<ULevelSequence>` | `nullptr` unless configured | `EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger"` | Sequence asset used to create the sequence player and actor. |
 `SequencePlaybackSettings` | `FMovieSceneSequencePlaybackSettings` | Engine-initialized settings | `EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger"` | Playback options passed when the sequence player is created. |
 `bDestroyAfterFinish` | `bool` | `true` | `EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger"` | Unloads the sequence player and actor from `SequenceFinished`; it does not destroy this trigger actor. |
 `bAllowMultipleExecution` | `bool` | `false` | `EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger", meta=(EditCondition="!bDestroyAfterFinish")` | Controls whether collision is re-enabled immediately after starting a sequence. It also participates in deciding whether a previously triggered actor is consumed on load. |
 `bLoadSequenceOnLevelStart` | `bool` | `true` | `EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger"` | When true, `BeginPlay` loads the sequence unless saved state says this trigger has already been consumed. If false, a valid overlap causes lazy loading. |
 `bStartEnabled` | `bool` | `true` | `EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger"` | Initial enabled state, further restricted by whether loaded save state marks this trigger consumed. |

`bWasTriggered` is a private `UPROPERTY(SaveGame)` flag. The current enabled state and strong/weak sequence references are private runtime state.

## Functions

### `ALimenLevelSequenceTrigger`

```cpp
ALimenLevelSequenceTrigger();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Disables ticking, applies the defaults listed above, generates a GUID string for `UniqueId` if it is `NAME_None`, creates the `TriggerBox`, enables it with `CollisionEnabledType`, and makes it the root component.

### `BeginPlay`

```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base implementation, binds the trigger box's begin-overlap event, and determines whether saved state has consumed the trigger (`bWasTriggered && (!bAllowMultipleExecution || bDestroyAfterFinish)`). If configured and not consumed, it loads the sequence; it then enables collision only when `bStartEnabled` is true and the trigger is not consumed.

### `EndPlay`

```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** C++ override
* **Parameters:** `EndPlayReason` — Unreal's reason for ending play; passed to the base implementation.
* **Returns:** None.
* **Behavior:** Removes the overlap binding, disables the trigger, unloads its sequence resources, then calls the base implementation.

### `SetTriggerEnabled`

```cpp
void SetTriggerEnabled(const bool bNewEnabled);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** `bNewEnabled` — True to accept overlap through the enabled collision mode; false to set collision to `NoCollision`.
* **Returns:** None.
* **Behavior:** Stores the enabled state and invokes `TriggerEnabledStateChanged`, which changes the trigger box collision mode. The state-change hook runs whenever this method is called.

### `IsEnabled`

```cpp
bool IsEnabled() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** None.
* **Returns:** The stored trigger-enabled flag.
* **Behavior:** Reads the flag set by `SetTriggerEnabled`.

### `ShouldSaveData`

```cpp
virtual bool ShouldSaveData() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Always `true`.
* **Behavior:** Declares that this trigger contributes save data.

### `ShouldLoadData`

```cpp
virtual bool ShouldLoadData() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Always `true`.
* **Behavior:** Declares that this trigger restores save data.

### `PreDataSaved`

```cpp
virtual void PreDataSaved() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty implementation; it does not alter state before saving.

### `PostDataSaved`

```cpp
virtual void PostDataSaved() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty implementation; it does not alter state after saving.

### `PreDataLoaded`

```cpp
virtual void PreDataLoaded() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty implementation; it does not alter state before loading.

### `PostDataLoaded`

```cpp
virtual void PostDataLoaded() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** If `bWasTriggered` is true and either multiple execution is disallowed or the sequence is configured to unload after finishing, disables the trigger and unloads the sequence. Otherwise it leaves the current runtime state unchanged.

### `GetUniqueDeterministicId`

```cpp
virtual FName GetUniqueDeterministicId() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** `UniqueId`.
* **Behavior:** Supplies this actor's configured/generated identifier to the save system.

### `TriggerBoxBeginOverlap`

```cpp
virtual void TriggerBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                    const FHitResult& SweepResult);
```
* **Specifiers:** `UFUNCTION()`; protected virtual overlap callback
* **Parameters:** `OverlappedComponent`, `OtherComp`, `OtherBodyIndex`, `bFromSweep`, and `SweepResult` — Collision callback data; the implementation does not inspect these values. `OtherActor` — Actor being tested for activation.
* **Returns:** None.
* **Behavior:** Ignores events when disabled, without a usable world, during world teardown, for a null actor/class, or when a nonempty allow-list does not contain the actor's exact class. It loads the sequence on demand if necessary and returns if no valid player/actor results. For an accepted overlap it marks `bWasTriggered`, starts playback, and broadcasts `OnTriggered` with `OtherActor`.

### `TriggerEnabledStateChanged`

```cpp
virtual void TriggerEnabledStateChanged(const bool bEnabled);
```
* **Specifiers:** Protected C++ virtual extension hook
* **Parameters:** `bEnabled` — New enabled state.
* **Returns:** None.
* **Behavior:** Sets the trigger box collision to `CollisionEnabledType` when true and `CollisionDisabledType` when false.

### `SequenceFinished`

```cpp
virtual void SequenceFinished();
```
* **Specifiers:** Protected C++ virtual callback
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Unloads the sequence player and actor only when `bDestroyAfterFinish` is true; it does not destroy the trigger actor.

### `LoadSequence`

```cpp
void LoadSequence();
```
* **Specifiers:** Private C++ helper
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Returns if the asset/world is unavailable or the world is tearing down. Otherwise unloads any previous player/actor and asks `ULevelSequencePlayer::CreateLevelSequencePlayer` to create replacements using the configured asset and playback settings. On success it retains a strong player reference, a weak actor reference, and binds the player's native-finished callback to `SequenceFinished`; invalid creation results are discarded.

### `UnloadSequence`

```cpp
void UnloadSequence();
```
* **Specifiers:** Private C++ helper
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Unbinds and stops a valid player, destroys and resets a valid sequence actor, and releases the strong player reference.

### `PlaySequence`

```cpp
void PlaySequence();
```
* **Specifiers:** Private C++ helper
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Returns unless both sequence references are valid. Otherwise starts player playback and sets enabled state to `bAllowMultipleExecution`.

### `IsSequenceLoaded`

```cpp
bool IsSequenceLoaded() const;
```
* **Specifiers:** Private C++ helper
* **Parameters:** None.
* **Returns:** True only when both the strong sequence-player reference and weak sequence-actor reference are valid.
* **Behavior:** Checks that the two objects required for playback are still available.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnTriggered` | `FLimenLevelSequenceTriggered(AActor* TriggeringActor)` | After an eligible overlap has a loaded sequence and `PlaySequence` is called; the argument is the actor that entered the volume. |

## Lifecycle & Usage Notes

- The constructor generates an identifier only when `UniqueId` is unset. Preserve that identifier when save data should continue to refer to the same placed trigger.
- `BeginPlay` binds overlap handling and loads the sequence according to `bLoadSequenceOnLevelStart`; with lazy loading enabled, a missing/unavailable sequence simply prevents that overlap from firing.
- A trigger is consumed on startup when it has previously fired and either multiple execution is disabled or destroy-after-finish is enabled. The same condition is applied after saved data is loaded.
- The allow-list compares `OtherActor->GetClass()` directly against entries, so a base class entry does not automatically admit an actor of a derived runtime class.
- `EndPlay` unbinds overlaps and releases resources. The sequence actor is held weakly while the player is held strongly until unload.

## Related
* [Level Sequence Trigger](limen-cinematics-system-level-sequence-trigger.md)
* [Level Sequence Trigger Quick Start](limen-cinematics-quickstart-level-sequence-trigger.md)
* [FLimenLevelSequenceTriggered API](limen-cinematics-api-f-limen-level-sequence-triggered.md)