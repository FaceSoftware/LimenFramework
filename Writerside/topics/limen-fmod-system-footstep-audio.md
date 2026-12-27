# Footstep Audio

 | |
 :--- | :--- |
 **Module** | `LimenFMOD` |
 **Entry Point** | `ULimenFMODStepAudioComponent` |
 **Dependencies** | `FMODStudio`, `Engine` (`UCharacterMovementComponent`), `PhysicsCore` (`UPhysicalMaterial`) |

## Overview & Problem Solved

This system plays footsteps from the distance a character has walked, choosing the FMOD event from the physical material of the current floor. It needs no animation notifies, so it works for first-person characters or any character without footstep animations.

Use animation notifies instead if each sound must line up exactly with a visible foot contact.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 `ULimenFMODStepAudioComponent` | Measures travel every tick and plays the mapped event once per stride. Derives from `ULimenFMODAudioComponent`, so it also follows the [pause state](limen-fmod-system-pause-aware-audio.md). Blueprint spawnable. |
 `FLimenFMODStepAudioData` | One mapping: a soft `PhysicalMaterial` reference and the `StepsAudio` event. Equality and hashing use only the material. |
 `UCharacterMovementComponent` | External source of the foot position, walkable-floor flag and floor physical material. |

### Configuration

 Property | Type | Default | Specifiers | Effect |
 :--- | :--- | :--- | :--- | :--- |
 `SoundSettingsList` | `TSet<FLimenFMODStepAudioData>` | Empty | `EditDefaultsOnly` | Material-to-event mappings. At most one entry per material. |
 `DistanceBetweenSteps` | `float` | `40.0` | `EditDefaultsOnly`, `ClampMin="0"` | Distance in Unreal units between steps. Zero, negative or non-finite values disable steps. |

The constructor also enables ticking, restricts it to the game thread and marks it as high priority.

## Lifecycle & Data Flow

1. **Initialization**
   * `BeginPlay` runs the parent's pause binding, then looks up the first `UCharacterMovementComponent` on the owner.
   * If one is found, the current based foot position is stored as the starting point.
2. **Activation**
   * `Activate(bReset)` acts when `bReset` is true or `ShouldActivate()` is true. It zeroes the distance accumulator, refreshes the stored position, enables ticking, sets the active flag and broadcasts `OnComponentActivated`.
   * It does not call `Super::Activate`, so activating the component does not itself play an event.
3. **Each tick**
   * `TickComponent` calls the parent tick, then `ShouldPlayStepAudio`.
   * `ShouldPlayStepAudio` measures the 3D distance between the current and stored foot positions and always stores the new position.
   * If the floor is not walkable, or the spacing is invalid, the accumulator is reset to zero and no step plays.
   * Otherwise the distance is added. When the total reaches `DistanceBetweenSteps`, the remainder is kept and one step is due.
   * For a due step, the component assigns `Event = FindFloorMaterialAudio(GetFloorMaterial())` and calls `Play()`.
   * The tick ends with `SetComponentTickEnabled(true)`, which overrides any tick disable made by the parent tick.
4. **Deactivation**
   * `Deactivate` acts only when the component is active. It calls `Stop()`, disables ticking, clears the active flag and broadcasts `OnComponentDeactivated`.
5. **Teardown**
   * The inherited `EndPlay` removes the pause binding and runs the FMOD component cleanup.

<!-- TODO: verify that UFMODAudioComponent::Play creates an instance from the newly assigned Event when a previous instance exists; the component writes the Event field directly instead of calling SetEvent -->

<!-- TODO: verify the inherited tick defaults and active-flag handling of UFMODAudioComponent: whether the component can tick before Activate, and whether it stays active after a step event finishes -->

## Decoupling & Extension Points

Three protected virtual functions separate timing, surface detection and sound selection:

 Function | Default behavior | Override to |
 :--- | :--- | :--- |
 `ShouldPlayStepAudio() const` | Distance accumulation on a walkable floor. | Change cadence, for example by speed or crouch state. |
 `GetFloorMaterial() const` | Returns `CurrentFloor.HitResult.PhysMaterial`. | Use another trace, or detect water or decals. |
 `FindFloorMaterialAudio(UPhysicalMaterial*) const` | Set lookup; returns `nullptr` for unmapped materials. | Add a fallback sound or choose by gameplay state. |

`MovementComponent` is a protected weak pointer, so a subclass can read it or assign it.

A fallback for unmapped surfaces, using an entry whose material is left empty:

```cpp
UFMODEvent* UMyStepAudioComponent::FindFloorMaterialAudio(UPhysicalMaterial* Material) const
{
	UFMODEvent* Found = Super::FindFloorMaterialAudio(Material);
	return Found ? Found : Super::FindFloorMaterialAudio(nullptr);
}
```

## Limitations & Edge Cases

* **Character movement only.** Without a `UCharacterMovementComponent` on the owner at `BeginPlay`, no steps play. A component added later is not picked up.
* **Floor materials must be returned by movement.** The default material lookup reads the movement floor hit. Unreal fills in its physical material only when the query asks for it (see [Quick Start](limen-fmod-quickstart-footstep-audio.md)).

<!-- TODO: verify engine behavior: CharacterMovement floor hits return a physical material only when the updated primitive has bReturnMaterialOnMove set -->

* **One step per tick.** A long frame or a teleport that ends on walkable ground produces at most one step.
* **Airborne travel is discarded**, together with any partial stride. Landing does not trigger a step by itself.
* **Vertical movement counts**, because the distance is three-dimensional.
* **Moving bases.** Positions are stored as `FBasedPosition`, which is meant to keep movement-base motion from counting as walking. No test covers this.

<!-- TODO: verify that standing still on a moving platform produces no steps -->

* **Unmapped material.** `Event` is set to `nullptr` and `Play()` is still called.
* **Override contract.** The default `GetFloorMaterial` uses `check()` on `MovementComponent`. If an overridden `ShouldPlayStepAudio` returns true without a valid movement component, override `GetFloorMaterial` too.
* **Networking.** The module has no replication, RPCs or local-control checks for steps. Each machine that ticks the component decides on its own.

## Related

* [Quick Start: Footstep Audio](limen-fmod-quickstart-footstep-audio.md)
* [Module Overview](limen-fmod-module-overview.md)
