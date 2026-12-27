# ALimenFMODAudioVolume

 | |
 :--- | :--- |
 **Module** | `LimenFMOD` |
 **Header** | `#include "Managers/LimenFMODAudioVolume.h"` |
 **Inherits** | `ALimenGameplayActor` |
 **Reflection** | `UCLASS(DisplayName="Limen FMOD Audio Volume")` |

## Purpose & Role

`ALimenFMODAudioVolume` is a non-ticking gameplay actor with box bounds that plays a 2D FMOD event while one or more eligible actors overlap it. Its integer priority coordinates playback when volumes overlap: a higher-priority volume records and stops intersecting lower-priority volumes, and can restart the highest-priority recorded volume when its own final eligible trigger actor leaves.

The volume owns its FMOD event instance, overlap bookkeeping, and deferred collision activation. It does not create a subsystem or expose a central volume manager. Configure the event, bounds, allowed classes, and priority on each actor instance.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `VolumeBounds` | `TObjectPtr<UBoxComponent>` | Constructor-created `UBoxComponent` named `VolumeBounds`, assigned as root | `EditAnywhere, BlueprintReadOnly, Category="FMOD Audio Volume"` | Collision bounds that report volume-volume and actor overlaps. Collision starts disabled and is set to query-only on the next tick after `BeginPlay`. |
 `ActorsAllowedToTrigger` | `TArray<TSubclassOf<AActor>>` | Empty array | `EditAnywhere, BlueprintReadOnly, Category="FMOD Audio Volume"` | Allowed exact actor classes. An empty array permits any valid actor except another `ALimenFMODAudioVolume`; a non-empty array is checked against `Test->GetClass()` using array membership, not a subclass test. |
 `AudioEvent` | `TObjectPtr<UFMODEvent>` | `nullptr` unless configured | `EditAnywhere, BlueprintReadOnly, Category="FMOD Audio Volume"` | FMOD event passed to `PlayEvent2D` when this volume starts. Playback is requested in 2D with the API's auto-play argument set to true. |
 `Priority` | `int32` | `0` | `EditAnywhere, BlueprintReadOnly, Category="FMOD Audio Volume", meta=(ClampMin="0")` | Relative priority used to track lower-priority overlapping volumes and select a volume to restart. Equal-priority volumes are not added as lower-priority candidates. |
 `EventInstance` | `FFMODEventInstance` | Empty instance `{}` | Private C++ member; not a `UPROPERTY` | FMOD instance owned and stopped by this volume. |
 `CollisionActivationTimerHandle` | `FTimerHandle` | Default constructed | Private C++ member; not a `UPROPERTY` | Handle for cancelling the one-tick deferred collision activation during `EndPlay`. |
 `IntersectingVolumes` | `TArray<TWeakObjectPtr<ALimenFMODAudioVolume>>` | Empty array | Private C++ member; not a `UPROPERTY` | Weak references to lower-priority volumes seen by this volume's begin-overlap handler. Expired entries are pruned during overlap processing. |
 `HigherPriorityVolumes` | `TArray<TWeakObjectPtr<ALimenFMODAudioVolume>>` | Empty array | Private C++ member; not a `UPROPERTY` | Weak references to higher-priority volumes currently intersecting this volume. An occupied higher-priority volume suppresses playback here. Expired entries are pruned during overlap processing. |
 `TriggeringActors` | `TArray<TWeakObjectPtr<AActor>>` | Empty array | Private C++ member; not a `UPROPERTY` | Weak references to eligible actors currently overlapping this volume. |

## Functions

### `ALimenFMODAudioVolume`
```cpp
ALimenFMODAudioVolume();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Disables actor ticking, creates the `VolumeBounds` box component, assigns it as the root component, and initializes `Priority` to zero.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Disables collision on `VolumeBounds`, binds the begin- and end-overlap handlers with unique dynamic bindings, and schedules a weak lambda for the next tick. That lambda enables query-only collision and calls `UpdateBodySetup()`. Calls the base `BeginPlay` after scheduling the activation.

### `EndPlay`
```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `EndPlayReason` — Unreal's reason for ending play; forwarded to the base implementation.
* **Returns:** Nothing.
* **Behavior:** Clears the pending collision-activation timer, removes this actor's overlap bindings, resets `TriggeringActors`, stops the FMOD instance with fadeout, and then calls the base `EndPlay`.

### `BoundsBeginOverlap`
```cpp
virtual void BoundsBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                const FHitResult& SweepResult);
```
* **Specifiers:** Protected `UFUNCTION()` overrideable callback.
* **Parameters:** Standard Unreal component overlap event data: the overlapped component, other actor and component, other body index, sweep flag, and sweep result.
* **Returns:** Nothing.
* **Behavior:** First prunes expired weak volume references. If `OtherActor` is another audio volume with a strictly lower priority, adds it uniquely to `IntersectingVolumes`. If it has a strictly higher priority, adds it to `HigherPriorityVolumes` and stops this event if that volume has an eligible occupant; equal-priority volumes are not added to either list. If the actor is not eligible to trigger this volume, processing stops. Otherwise it prunes invalid or no-longer-eligible trigger entries, adds the actor uniquely, starts this event only when no occupied higher-priority volume suppresses it, and stops every recorded lower-priority volume.

### `BoundsEndOverlap`
```cpp
virtual void BoundsEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                              UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
```
* **Specifiers:** Protected `UFUNCTION()` overrideable callback.
* **Parameters:** Standard Unreal component end-overlap data: the overlapped component, other actor and component, and other body index.
* **Returns:** Nothing.
* **Behavior:** Prunes expired volume references. If `OtherActor` is still overlapping this bounds component (for example, through another primitive component), returns without removing its actor-level overlap record. Once the actor has fully left, removes it from the intersecting-volume arrays if it is another audio volume, removes it from `TriggeringActors`, and prunes actors that are no longer eligible. If no trigger entry was removed, or another eligible actor remains, it returns without stopping playback. Otherwise it stops this event, then selects the valid recorded lower-priority volume with the greatest priority that still has an eligible occupant and is not suppressed, and asks that volume to start.

### `CanActorTriggerThis`
```cpp
bool CanActorTriggerThis(const AActor* Test) const;
```
* **Specifiers:** Protected C++ method.
* **Parameters:** `Test` — Actor to validate; a null, invalid, or being-destroyed actor is rejected.
* **Returns:** `true` when the actor is valid and not being destroyed, and either the allow-list is empty and the actor is not another audio volume, or the actor's exact runtime class is in the non-empty allow-list.
* **Behavior:** Performs validity/destruction checks, always rejects other `ALimenFMODAudioVolume` actors when the allow-list is empty, and otherwise checks exact class membership. For a non-empty list it does not use `IsA` to accept derived classes of listed classes.

### `HasEligibleOccupant`
```cpp
bool HasEligibleOccupant() const;
```
* **Specifiers:** Private C++ method.
* **Parameters:** None.
* **Returns:** `true` if at least one tracked trigger actor is still valid, not being destroyed, and allowed by this volume's class filter.
* **Behavior:** Searches `TriggeringActors` with `CanActorTriggerThis`; it ignores stale or ineligible entries without modifying the array.

### `IsSuppressed`
```cpp
bool IsSuppressed() const;
```
* **Specifiers:** Private C++ method.
* **Parameters:** None.
* **Returns:** `true` if a valid intersecting higher-priority volume currently has an eligible occupant.
* **Behavior:** Searches `HigherPriorityVolumes` and asks each valid volume whether it has an eligible occupant. It does not remove expired references; overlap handlers do that pruning.

### `StartPlayingEvent`
```cpp
void StartPlayingEvent();
```
* **Specifiers:** Private C++ method.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** If an existing FMOD instance is valid, requests its playback state. When that query succeeds and the state is anything except `FMOD_STUDIO_PLAYBACK_STOPPING`, returns without starting another event; this also treats a queued start that still reports `STOPPED` as already requested. If the instance is invalid, the query fails, or the state is `STOPPING`, calls `PlayEvent2D(this, AudioEvent.Get(), true)` and stores the returned instance.

### `StopPlayingEvent`
```cpp
void StopPlayingEvent();
```
* **Specifiers:** Private C++ method.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls `EventInstanceStop(EventInstance, true)`, requesting a fadeout stop for this volume's event.

## Lifecycle & Usage Notes

- Collision is deliberately disabled in `BeginPlay` and enabled on the next tick. `EndPlay` cancels that deferred action and removes delegate bindings before base teardown.
- Trigger class filtering is exact class membership when the allow-list is non-empty; listing a parent class does not by itself make a child-class actor eligible. With an empty list, other audio-volume actors are still excluded.
- Only strictly lower-priority intersecting volumes are recorded by a volume. Equal priorities do not establish a resume relationship through this bookkeeping.
- Initial playback starts after an eligible actor begins overlap, unless an occupied higher-priority volume suppresses it. When the last eligible trigger leaves, the current event is faded out before the highest-priority eligible, unsuppressed lower-priority volume is asked to restart.
- Triggering overlaps are tracked by actor rather than component or body. End-overlap processing checks whether the actor is still overlapping the bounds before removing its actor-level entry, so the actor remains tracked until its final overlapping component leaves.
- This class declares no custom delegates or events. Its private overlap arrays are weak references, while the FMOD event instance is explicitly stopped in `EndPlay`.

## Related
* [Audio Volumes](limen-fmod-system-audio-volumes.md)
* [Quick Start: Audio Volumes](limen-fmod-quickstart-audio-volumes.md)
* [Module Overview](limen-fmod-module-overview.md)