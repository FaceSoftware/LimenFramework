# Step Audio

 | |
 :--- | :--- |
 **Module** | `LimenLocomotion` |
 **Entry Point** | `ULimenStepAudioComponent` |
 **Dependencies** | `Engine`, `AIModule`, `PhysicsCore` |

## Overview & Problem Solved

`ULimenStepAudioComponent` plays footsteps without animation notifies. It samples the owner's speed, traces for the ground's physical material, picks the matching sound and schedules it with a speed-dependent delay. Steps at or above a chosen speed are also reported to AI hearing.

Use it when step timing can follow speed. If footsteps must line up exactly with animation frames, use animation notifies instead.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenStepAudioComponent`](limen-locomotion-api-ulimen-step-audio-component.md) | `UAudioComponent` subclass that owns the timing, ground trace, playback and AI noise. |
 [`ULimenCharacterMovementAudioData`](limen-locomotion-api-ulimen-character-movement-audio-data.md) | Data asset mapping one `PhysicalMaterial` to `StepsAudio` and an `Attenuation`. All three are soft references. |
 `StepsSoundDelayBySpeed` | `TMap<double, FVector2D>`: speed to (delay in seconds, volume multiplier). |
 `SoundSettingsList` | Soft references to the data assets this component can use. |

The component reads velocity from any `UPawnMovementComponent` on its owner. It has no dependency on `ULimenMovementComponent`.

## Lifecycle & Data Flow

### Initialization

The constructor sets:

 Setting | Default |
 :--- | :--- |
 Tick interval | `1/32` s, game thread only |
 `bDisableParameterUpdatesWhilePlaying` | `true` |
 `bCanPlayMultipleInstances` | `true` |
 `Sound` | `nullptr` |
 `bPlayIn3DSpace` | `true` |
 `LineTraceCollisionChannel` | `ECC_Visibility` |
 `LineTraceTolerance` | `10` |
 `MinimumSilentSpeed` | `400` |
 `StepsSoundDelayBySpeed`, `SoundSettingsList` | Empty |

All `Limen` category properties are `EditDefaultsOnly` and private, so they are configured in Blueprint defaults, not from C++.

`BeginPlay` runs in this order:

1. Calls `Super`.
2. If `bPlayIn3DSpace` is `false`, sets `bAllowSpatialization` to `false`.
3. Remembers the component's authored `AttenuationSettings` as the fallback.
4. Configures the trace to ignore the owner and return physical materials.
5. Finds the owner's `UPawnMovementComponent`. It is looked up only once.
6. Caches the AI perception system if the world has one.

### Runtime Execution

**Each tick**

1. Returns immediately, without calling `Super`, if there is no movement component or world.
2. Reads `Velocity.Length()`, which includes vertical speed.
3. Looks up the delay and volume for that speed.
4. Traces for the ground material and, if one is found, looks up its sound.
5. If the speed is not nearly zero, it sets the volume multiplier, starts the non-looping step timer if it is not already active, and stores the sound and material.

A steady speed therefore keeps producing steps: after each one, the next tick starts the timer again.

**Speed curve**

`GetStepAudioDelayAndVolumeLevelForVelocity` finds the nearest keys below and above the speed, whatever the map's insertion order, and interpolates linearly between them. Speeds outside the range clamp to the end entries, and an empty map returns `(0, 0)`. A delay of zero or less does not start a timer, so an unconfigured component is silent.

**Ground trace**

`GetStepPhysicalMaterial` takes the owner's colliding bounds and line traces from their center down to `LineTraceTolerance` below the bottom, on `LineTraceCollisionChannel`.

**Sound lookup**

`GetStepSoundToPlay` walks `SoundSettingsList` in order, skipping null entries, and synchronously loads each data asset until one matches the material. It then keeps that asset as the current audio data and synchronously loads its `Attenuation` and `StepsAudio`. The first matching entry wins. If nothing matches, it clears the current audio data and returns `nullptr`. In editor builds, an `ensureAlways` reports null entries.

**Playback**

When the timer fires, `PlayStepAudio` (`BlueprintCallable`):

1. Returns if there is no movement component or world.
2. Assigns the stored sound to `Sound`.
3. Sets `AttenuationSettings` to the current data asset's `Attenuation`, or to the authored attenuation when the asset has none.
4. Calls `Play(0)`.
5. If the current speed is at least `MinimumSilentSpeed`, registers an AI noise event.

The next step is scheduled by a later tick, so the real interval can exceed the configured delay by up to one tick interval.

**AI noise**

The event is an `FAINoiseEvent` with the owner as instigator, the component's location and loudness `1`. Its maximum range is the `FalloffDistance` of the current data asset's attenuation, and `1000` when there is no current data asset or loaded attenuation. The attenuation's inner shape extents are not added to the range. Without a perception system the event is skipped.

AI perception normally lives on the server. The component ticks on every machine that has it, so the server produces its own noise events from the velocity it holds for each pawn.

### Teardown

`EndPlay` calls `Super`, clears the step timer, restores the authored attenuation and releases the movement, perception, audio data, material and sound references. A later `PlayStepAudio` does nothing.

## Decoupling & Extension Points

 Extension Point | Purpose |
 :--- | :--- |
 `GetStepPhysicalMaterial` | Protected virtual. Use a shape trace, multiple feet or water volumes. |
 `GetStepAudioDelayAndVolumeLevelForVelocity` | Protected virtual. Replace the speed curve. |
 `GetStepSoundToPlay` | Protected virtual. Choose sounds another way. It is only called with a non-null material. |
 `PlayStepAudio` | Callable from Blueprint or C++ to play the stored step. It is not virtual. |
 `ULimenCharacterMovementAudioData` | Add surfaces by adding assets, with no code changes. |

The data assets list is private, so a `GetStepSoundToPlay` override cannot read it.

## Limitations & Edge Cases

* **A scheduled step still plays after stopping.** Stopping does not clear the timer.
* **A new delay applies from the next step.** A timer that is already running is not rescheduled when the speed changes.
* **`bPlayIn3DSpace` is read once.** It is applied in `BeginPlay`.
* **Component attenuation overrides win.** The data asset's attenuation is assigned to `AttenuationSettings`. The engine ignores that property while **Override Attenuation** is enabled on the component.
* **Broken data asset references are not handled.** A `SoundSettingsList` entry with a path that fails to load is not null, so the result of `LoadSynchronous` is dereferenced and can crash.
* **Noise does not require an audible step.** Surfaces with no matching data, and fast falls or jumps, still report noise when a scheduled step fires above `MinimumSilentSpeed`.
* **The default silent threshold equals the default walk speed.** With `ULimenMovementComponent` defaults, normal walking at `400` is already audible to AI.
* **Previous surface data in the air.** The current audio data is cleared by a material with no match, but not when the trace finds no material. Noise reported then uses the last surface's range.
* **Synchronous loads.** The first use of each data asset, sound and attenuation can hitch.
* **Per-tick cost.** The trace and lookup run at 32 Hz even while the owner stands still.
* **Surfaces without a physical material** typically report the engine's default physical material. Add a data asset for it if they should make sound.

<!-- BUG: ULimenStepAudioComponent::GetStepSoundToPlay dereferences Data.LoadSynchronous() without a null check, so a broken soft reference can crash -->

## Related

* [Quick Start: Step Audio](limen-locomotion-quickstart-step-audio.md)
* [Movement](limen-locomotion-system-movement.md)
* [Camera Shake](limen-locomotion-system-camera-shake.md)
* [Module Overview](limen-locomotion-overview.md)
