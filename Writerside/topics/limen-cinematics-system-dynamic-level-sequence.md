# Dynamic Level Sequence

 | |
 :--- | :--- |
 **Module** | `LimenCinematics` |
 **Entry Point** | `ULimenDynamicLevelSequenceComponent` |
 **Dependencies** | `Engine`, `LevelSequence`, `MovieScene` |

## Overview & Problem Solved

`ULimenDynamicLevelSequenceComponent` gives any actor its own sequence playback without placing an `ALevelSequenceActor` in the level. It loads a soft-referenced sequence when activated, spawns and configures the sequence actor, and releases both on deactivation or `EndPlay`.

Use it for playback driven by gameplay code. For volume-driven cutscenes with save support, use the [Level Sequence Trigger](limen-cinematics-system-level-sequence-trigger.md).

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenDynamicLevelSequenceComponent`](limen-cinematics-api-u-limen-dynamic-level-sequence-component.md) | Blueprint-spawnable component that maps activation to the sequence player's lifetime. |
 `TSoftObjectPtr<ULevelSequence>` (`LevelSequenceAsset`) | Asset to load on activation. |
 `FMovieSceneSequencePlaybackSettings` (`PlaybackSettings`) | Applied to the sequence actor and player during setup. |
 `ALevelSequenceActor` | Spawned during setup and tracked by a weak pointer. |
 `ULevelSequencePlayer` | Provided by the spawned actor. Its events drive `IsPlaying()`. |

The key split is:

- **Activation** loads the asset and builds the player.
- **`PlaySequence()` / `StopSequence()`** only control an existing player.

`bAutoActivate` is `true` by default.

## Lifecycle & Data Flow

### Activation

`Activate(bool bReset)` returns without doing anything (including the base class call) when there is no game world or the world is tearing down. Otherwise it evaluates `ShouldActivate()`, calls `Super::Activate(bReset)`, and then:

 Case | Result |
 :--- | :--- |
 `bReset == true` | Releases any existing player, then sets up a new one. |
 `bReset == false` and `ShouldActivate()` was true | Sets up a player. |
 Otherwise | No setup. |

`ShouldActivate()` requires the base component condition (not already active) **and** a non-null `LevelSequenceAsset` path.

With `bAutoActivate`, the engine calls `Activate(true)` while initializing the component, so the player normally exists before the owner's `BeginPlay`.

### Setup

1. Loads the asset with `LoadSynchronous()`. This blocks the game thread.
2. Spawns an `ALevelSequenceActor` with default spawn parameters.
3. Applies `PlaybackSettings`, calls `SetSequence` and `InitializePlayer`.
4. Binds `OnPlay`, `OnPlayReverse`, `OnStop`, `OnPause`, and `OnFinished`.

If the load fails, nothing is spawned. If the spawn or player is invalid, the partial state is released. In both cases the component can still be marked active with no player, so check `GetSequencePlayer()` rather than `IsActive()`.

### Playback

- `PlaySequence()` requires an active component and a player. It queues `Play()` for the **next tick**. Calling it again before then replaces the queued call.
- `StopSequence()` always cancels a queued play. If the component is active and set up, it also stops the player.
- `IsPlaying()` returns a cached flag. It is `false` between `PlaySequence()` and the next tick.

 Player event | Handler | `IsPlaying()` |
 :--- | :--- | :--- |
 `OnPlay` | `SequencePlay()` | `true` |
 `OnPlayReverse` | `SequencePlayReverse()` | `true` |
 `OnStop` | `SequenceStop()` | `false` |
 `OnPause` | `SequencePause()` | `false` |
 `OnFinished` | `SequenceFinished()` | `false` |

These handlers only record state. Calling them does not start, pause, or stop playback, even though some header comments suggest otherwise.

### Teardown

`Deactivate()` releases the player when the component was active. `EndPlay()` always releases it. Releasing cancels the queued play, clears the playing flag, unbinds the events, stops the player, destroys the sequence actor, and drops the asset reference.

## Decoupling & Extension Points

 Hook | Kind | Purpose |
 :--- | :--- | :--- |
 `PlaySequence`, `StopSequence`, `IsPlaying`, `GetSequencePlayer` | `BlueprintCallable` | Control and query playback. |
 `SequencePlay`, `SequencePlayReverse`, `SequenceStop`, `SequencePause`, `SequenceFinished` | Protected `virtual` | React to player events. Call `Super`. |
 `Activate`, `Deactivate`, `ShouldActivate` | `virtual` overrides | Change when the player is built or released. |

The component declares no delegates. For pause, reverse, or seeking, use the player returned by `GetSequencePlayer()`.

## Limitations & Edge Cases

- **No public asset setter.** `LevelSequenceAsset` is `protected`. To swap it at runtime, add a setter in a C++ subclass and then call `Activate(true)`.
- **Settings are applied at setup.** Changing `LevelSequenceAsset` or `PlaybackSettings` has no effect on an existing player.
- **New player per setup.** External bindings to a previous player do not carry over.
- **Reactivation interrupts playback.** `Activate(true)` stops and rebuilds the player.
- **Synchronous load.** Large sequences can hitch on activation unless preloaded.
- **Game worlds only.** Activation does nothing in editor or preview worlds.
- **Auto Play.** The component never reads `bAutoPlay`; whether the engine honors it depends on when setup happens. Call `PlaySequence()` explicitly. <!-- TODO: verify engine auto-play behavior for this spawn path. -->
- **No network logic.** The component has no replication or RPCs; playback is local.

## Related

* [Quick Start: Dynamic Level Sequence](limen-cinematics-quickstart-dynamic-level-sequence.md)
* [`ULimenDynamicLevelSequenceComponent` API Reference](limen-cinematics-api-u-limen-dynamic-level-sequence-component.md)
* [Module Overview](limen-cinematics-overview.md)
