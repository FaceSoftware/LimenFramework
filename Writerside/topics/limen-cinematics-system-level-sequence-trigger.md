# Level Sequence Trigger

 | |
 :--- | :--- |
 **Module** | `LimenCinematics` |
 **Entry Point** | `ALimenLevelSequenceTrigger` |
 **Dependencies** | `Engine`, `LevelSequence`, `MovieScene`, `LimenCore` (`ALimenGameplayActor`), `LimenSaveSystem` (`ILimenSaveObjectInterface`) |

## Overview & Problem Solved

`ALimenLevelSequenceTrigger` is a placeable box volume that plays a Level Sequence when an eligible actor enters it. It handles actor filtering, single or repeated use, sequence player ownership and cleanup, and records in save data that it has fired.

Use it for volume-driven cutscenes. To start a sequence from gameplay code without a volume, use the [Dynamic Level Sequence](limen-cinematics-system-dynamic-level-sequence.md) component.

The trigger does not change player input or the view target itself. Any camera or input effect comes from the sequence and its playback settings.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenLevelSequenceTrigger`](limen-cinematics-api-a-limen-level-sequence-trigger.md) | Blueprintable actor that filters overlaps and controls playback. |
 `UBoxComponent` (`TriggerBox`) | Root component and overlap volume. |
 `ULevelSequence` (`LevelSequenceToPlay`) | Hard-referenced sequence asset. |
 `ULevelSequencePlayer` | Created at runtime and held by a `TStrongObjectPtr`. |
 `ALevelSequenceActor` | Spawned with the player and tracked by a weak pointer. |
 [`FLimenLevelSequenceTriggered`](limen-cinematics-api-f-limen-level-sequence-triggered.md) | Type of the `OnTriggered` delegate, with one `AActor*` parameter. |
 `ILimenSaveObjectInterface` | Contract that lets the save system persist the trigger. |

### Configuration

 Property | Default | Effect |
 :--- | :--- | :--- |
 `UniqueId` | New GUID string | Key returned by `GetUniqueDeterministicId()`. |
 `ActorsAllowedToTrigger` | Empty | Empty accepts any actor. Otherwise the actor's class must be listed exactly. |
 `LevelSequenceToPlay` | None | Sequence to play. |
 `SequencePlaybackSettings` | Engine defaults | Passed to the player when it is created. |
 `bDestroyAfterFinish` | `true` | Releases the player and sequence actor on finish. It does **not** destroy the trigger. |
 `bAllowMultipleExecution` | `false` | Keeps the trigger enabled after playing. Greyed out in the editor while `bDestroyAfterFinish` is set. |
 `bLoadSequenceOnLevelStart` | `true` | Creates the player at `BeginPlay` instead of on the first overlap. Skipped for a consumed trigger. |
 `bStartEnabled` | `true` | Enabled state applied at `BeginPlay`. A consumed trigger starts disabled regardless. |

The module does not set a collision profile or box extent. Configure `TriggerBox` for your project.

## Lifecycle & Data Flow

### Initialization

1. The constructor disables ticking, sets the defaults, generates `UniqueId`, and creates `TriggerBox` with `QueryAndPhysics` collision.
2. `BeginPlay()` binds `TriggerBoxBeginOverlap` and works out whether the trigger is **consumed**: `bWasTriggered && (!bAllowMultipleExecution || bDestroyAfterFinish)`.
3. It creates the player if `bLoadSequenceOnLevelStart` is set and the trigger is not consumed.
4. It calls `SetTriggerEnabled(bStartEnabled && !bConsumed)`.

"Loading" here means creating the player and sequence actor. The asset itself is a hard reference and is already loaded with the actor. Creation is skipped when there is no sequence or the world is tearing down, and a partially created sequence actor is destroyed on failure.

### Overlap

The overlap is ignored if the trigger is disabled, the world is missing or tearing down, the other actor is null, or its class is not allowed. Otherwise:

1. The player is created if it does not exist. If that fails, the trigger is **not** consumed and can be tried again.
2. `bWasTriggered` is set.
3. `Play()` is called, and the trigger's enabled state is set to `bAllowMultipleExecution`.
4. `OnTriggered` is broadcast with the overlapping actor.

### Finish

The player's `OnNativeFinished` calls `SequenceFinished()`. With `bDestroyAfterFinish`, it unbinds, stops the player, and destroys the sequence actor. Without it, the player is kept for reuse.

### Teardown

`EndPlay()` unbinds the overlap delegate, disables the trigger, and releases the player and sequence actor. Destroying the trigger therefore also stops its sequence.

### Enable and Disable

`SetTriggerEnabled` stores the flag and calls `TriggerEnabledStateChanged`, which switches the box between `QueryAndPhysics` and `NoCollision`. Re-enabling a used single-use trigger arms it again, and the player is recreated if it was released.

### Save and Load

 Member | Behavior |
 :--- | :--- |
 `ShouldSaveData()`, `ShouldLoadData()` | Always `true`. |
 `PreDataSaved()`, `PostDataSaved()`, `PreDataLoaded()` | Empty. |
 `PostDataLoaded()` | If `bWasTriggered` and either `bAllowMultipleExecution` is false or `bDestroyAfterFinish` is true, disables the trigger and releases the player. |
 `bWasTriggered` | The only `SaveGame` property declared by the class. |

The enabled flag is not saved. `PostDataLoaded()` only ever disables: loading data in which the trigger had not fired does not re-enable a trigger that is currently disabled. How actors are discovered and serialized is the responsibility of `LimenSaveSystem`.

A consumed trigger stays disabled whether save data is applied before or after `BeginPlay()`. Before it, `BeginPlay()` checks `bWasTriggered`. After it, `PostDataLoaded()` disables the trigger and releases the player.

## Decoupling & Extension Points

 Hook | Kind | Purpose |
 :--- | :--- | :--- |
 `OnTriggered` | `BlueprintAssignable` delegate | React to activation without subclassing. |
 `SetTriggerEnabled`, `IsEnabled` | `BlueprintCallable` | Arm or disarm from other gameplay code. |
 `TriggerBoxBeginOverlap` | Protected `virtual` | Add filtering before calling `Super`. |
 `TriggerEnabledStateChanged` | Protected `virtual` | Change what enabling means. `Super` toggles collision. |
 `SequenceFinished` | Protected `virtual` | React to completion. `Super` performs the release. |

There is no finished delegate. Override `SequenceFinished()` to observe completion.

`CollisionEnabledType` and `CollisionDisabledType` are mutable `inline static` members, so changing them affects every trigger instance.

## Limitations & Edge Cases

- **The actor is never destroyed.** Despite its name, `bDestroyAfterFinish` only releases the sequence player and sequence actor.
- **Both repeat flags set.** The editor greys out `bAllowMultipleExecution` while `bDestroyAfterFinish` is set, but does not clear it. With both `true` (also possible from C++), the trigger can replay during the session, yet counts as consumed after `BeginPlay()` or `PostDataLoaded()` sees a saved `bWasTriggered`. <!-- TODO: verify whether this combination is intended. -->
- **Exact class filter.** Listing a base class such as `APawn` does not accept its subclasses, including Blueprint children. <!-- TODO: verify whether exact-class matching is intended. -->
- **Any actor by default.** With an empty filter, projectiles and physics props can activate the trigger.
- **Repeated overlaps.** With multiple execution enabled, every eligible overlap calls `Play()` and broadcasts `OnTriggered`, even while the sequence is already playing. The class does not rewind the player.
- **Looping sequences** that never finish never reach `SequenceFinished()`.
- **Actors already inside.** The class does not query existing overlaps at `BeginPlay`.
- **Identifier uniqueness.** Copied actors can carry the same `UniqueId`, and runtime-spawned triggers get a new ID on each spawn. Check IDs on any trigger whose state must persist. <!-- TODO: verify UniqueId behavior for duplicated actors and Blueprint subclass instances. -->
- **Auto Play.** Leave it off in `SequencePlaybackSettings`. The engine's sequence actor may honor it independently of the overlap. <!-- TODO: verify engine auto-play behavior for players created at BeginPlay. -->
- **No network logic.** The class has no authority checks or RPCs. Each machine that detects the overlap plays its own local sequence.

## Related

* [Quick Start: Level Sequence Trigger](limen-cinematics-quickstart-level-sequence-trigger.md)
* [`ALimenLevelSequenceTrigger` API Reference](limen-cinematics-api-a-limen-level-sequence-trigger.md)
* [`FLimenLevelSequenceTriggered` API Reference](limen-cinematics-api-f-limen-level-sequence-triggered.md)
* [Module Overview](limen-cinematics-overview.md)
