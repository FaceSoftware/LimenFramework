# Audio Volumes

 | |
 :--- | :--- |
 **Module** | `LimenFMOD` |
 **Entry Point** | `ALimenFMODAudioVolume` |
 **Dependencies** | `FMODStudio` (`UFMODBlueprintStatics`), `LimenCore` (`ALimenGameplayActor`), `Engine` (`UBoxComponent`) |

## Overview & Problem Solved

An audio volume plays a 2D FMOD event, such as area music or a room ambience, while at least one eligible actor is inside a box. Volumes can intersect, and `Priority` decides which one should be heard. An occupied higher-priority volume suppresses the lower-priority volumes it intersects. No manager object is involved: volumes detect each other through the same overlap events they use for actors.

Use a positioned emitter instead for sounds that should be spatialized. For that, see [Pause-Aware Audio](limen-fmod-system-pause-aware-audio.md).

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 `ALimenFMODAudioVolume` | Owns the box, the event instance, the list of actors inside, and two lists of intersecting volumes: lower-priority and higher-priority. Listed in the editor as **Limen FMOD Audio Volume**. |
 [`ALimenGameplayActor`](limen-core-api-limen-gameplay-actor.md) | Base class. Provides replication, always-relevancy and remove-from / add-to gameplay states. |
 `UBoxComponent` (`VolumeBounds`) | Root component that reports overlaps. |

### Configuration

 Property | Type | Default | Specifiers | Effect |
 :--- | :--- | :--- | :--- | :--- |
 `VolumeBounds` | `TObjectPtr<UBoxComponent>` | Engine box defaults | `EditAnywhere, BlueprintReadOnly` | Size and collision responses of the trigger. |
 `AudioEvent` | `TObjectPtr<UFMODEvent>` | `nullptr` | `EditAnywhere, BlueprintReadOnly` | Event played with `PlayEvent2D`. |
 `ActorsAllowedToTrigger` | `TArray<TSubclassOf<AActor>>` | Empty | `EditAnywhere, BlueprintReadOnly` | Allowed classes, matched **exactly**. Empty allows any actor except audio volumes and their subclasses. |
 `Priority` | `int32` | `0` | `EditAnywhere, BlueprintReadOnly`, `ClampMin="0"` | Higher values win over lower values. |

All four are protected in C++. Actor ticking, enabled by the base class, is turned off.

## Lifecycle & Data Flow

### Initialization

`BeginPlay` disables collision on the box, binds the begin and end overlap handlers, schedules a next-tick timer, then calls `Super::BeginPlay`. The timer sets the box to `QueryOnly` and calls `UpdateBodySetup`. This delays overlap detection by one frame, and replaces whatever **Collision Enabled** value was set on the box.

<!-- TODO: verify that enabling collision on the next tick raises begin-overlap events for actors already inside the box -->

### Begin overlap

1. Expired entries are pruned from both volume lists.
2. If the other actor is an audio volume:
   * with a **strictly lower** priority, it is added to the lower-priority list;
   * with a **strictly higher** priority, it is added to the higher-priority list, and this volume stops at once if that volume has an eligible occupant;
   * with an equal priority, it is not tracked.
3. `CanActorTriggerThis` rejects null, destroyed, dying or disallowed actors. With an empty allow list it also rejects audio volumes. Processing stops here for rejected actors.
4. Ineligible entries are pruned from the triggering-actor list, and the new actor is added once.
5. `StartPlayingEvent` runs, unless the volume is suppressed. The actor stays tracked either way.
6. `StopPlayingEvent` is called on every tracked lower-priority volume.

### End overlap

1. Expired entries are pruned from both volume lists.
2. If the other actor is not being destroyed and the box still overlaps it, processing stops. An actor with several components therefore stays until its last component leaves.
3. If the other actor is a volume, it is removed from both volume lists.
4. The actor is removed from the triggering list, and ineligible entries are pruned.
5. Processing stops if the actor was not tracked, or other actors remain.
6. This volume stops.
7. From its lower-priority list, the highest-priority volume that has an eligible occupant and is not suppressed is started. Among equal values, the first one wins.

### Priority suppression

A volume is **suppressed** while at least one intersecting higher-priority volume has an eligible occupant. The rule is applied at three points, so the result does not depend on which volume the actor enters first:

 Event | Effect |
 :--- | :--- |
 An actor enters the higher volume | The higher volume stops its lower-priority volumes. |
 An actor enters the lower volume | `IsSuppressed` blocks the start. |
 The lower volume registers an already occupied higher volume | The lower volume stops itself. |

The last case covers actors that are already inside at level start, whatever order the overlap callbacks arrive in.

### Playback

* `StartPlayingEvent` does nothing if the stored instance is valid and its state is not `STOPPING`. This also covers a start that is queued but not yet processed, which can still report `STOPPED`. Otherwise it calls `UFMODBlueprintStatics::PlayEvent2D` with auto-play.
* `StopPlayingEvent` calls `EventInstanceStop` with release, so the event fades out as authored.
* A volume that resumes after suppression starts its event again from the beginning, on a new instance, unless the old instance is still active and not yet stopping.
* A one-shot event is not replayed by the volume when it ends. A later eligible entry can start it again once the old instance is gone.
* If no instance can be created, for example for a missing event or with no FMOD runtime, the volume keeps tracking actors and stays silent.

<!-- TODO: verify that a stop followed by a start within the same FMOD update restarts the event, rather than still reading the old non-STOPPING state -->

### Teardown

`EndPlay` clears the activation timer, removes the overlap bindings, clears the triggering actors and stops the event, then calls `Super::EndPlay`. It does not clear the two volume lists. Other volumes hold weak references, and an ended volume no longer counts as occupied.

## Decoupling & Extension Points

* `BoundsBeginOverlap` and `BoundsEndOverlap` are protected virtual functions. Override them to add behavior, and call `Super` to keep the bookkeeping.
* `CanActorTriggerThis` is protected but **not** virtual. Filtering rules beyond the class list require overriding the overlap handlers.
* `StartPlayingEvent`, `StopPlayingEvent`, `HasEligibleOccupant`, `IsSuppressed`, the event instance and all three tracking lists are private.
* The module declares no delegates for volume state.

## Limitations & Edge Cases

* **Only one volume resumes.** When a higher volume empties, it starts a single lower volume. Other lower volumes that are occupied and no longer suppressed stay silent until an actor enters them again. This includes equal-priority volumes that were both playing before.

<!-- BUG: ALimenFMODAudioVolume::BoundsEndOverlap resumes only one lower-priority volume, leaving other occupied and unsuppressed volumes silent -->

* **Suppression is per volume, not per actor.** One eligible actor in the higher volume silences the whole lower volume, including for actors in parts of it that the higher volume does not cover.
* **Volumes must detect each other.** Priority works only if each box receives a begin-overlap for the other. Check the collision responses and overlap event settings if you change them on `VolumeBounds`.
* **Separating volumes at runtime** lifts suppression but does not start the lower volume.
* **Destroying the playing volume** does not resume the volumes it silenced.
* **Equal priorities** do not suppress each other. Both play.
* **Negative priorities** can only be set from C++, because `ClampMin` restricts the editor only. A volume with a negative priority is never picked for resume.
* **Exact class matching.** Listing `ACharacter` does not allow your character subclass or a Blueprint child.
* **Listing a volume class.** Adding the exact audio volume class to the allow list lets volumes of that class count as occupants again.
* **No pause following.** Volume events are not connected to the Limen pause delegate.
* **Multiplayer.** There is no locally-controlled check, and the sound is 2D. Any matching actor overlapping on a machine, including another player or an AI, starts it there.
* **Gameplay state.** `RemoveFromGameplay` disables actor collision. Stopping the sound then depends on the engine raising end-overlap events.

<!-- TODO: verify that RemoveFromGameplay ends existing overlaps and therefore stops volume playback -->

## Related

* [Quick Start: Audio Volumes](limen-fmod-quickstart-audio-volumes.md)
* [Module Overview](limen-fmod-module-overview.md)
