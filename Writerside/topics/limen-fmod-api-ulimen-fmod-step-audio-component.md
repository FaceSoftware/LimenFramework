# ULimenFMODStepAudioComponent

 | |
 :--- | :--- |
 **Module** | `LimenFMOD` |
 **Header** | `#include "Components/LimenFMODStepAudioComponent.h"` |
 **Inherits** | `ULimenFMODAudioComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenFMODStepAudioComponent` derives from the pause-aware FMOD component and plays the FMOD event mapped to the physical material beneath its owner. It samples the owning actor's character feet position, accumulates travel distance, and attempts one step event whenever the configured stride threshold is reached.

It expects an owner with a `UCharacterMovementComponent`; it does not trace the world independently or choose a left/right foot. Surface mappings are configured through `SoundSettingsList`. The component manages its own stride accumulator and activation/tick behavior, while event playback uses the inherited FMOD component.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `SoundSettingsList` | `TSet<FLimenFMODStepAudioData>` | Empty set | `EditDefaultsOnly, Category="Step Audio Component"` | Physical-material/event mappings. Entries are keyed by `FLimenFMODStepAudioData::PhysicalMaterial`. |
 `DistanceBetweenSteps` | `float` | `40.f` | `EditDefaultsOnly, Category="Step Audio Component", meta=(ClampMin="0")` | Feet travel distance between step events, in Unreal units. At runtime, non-finite or non-positive values disable step triggering and clear the accumulated distance. |
 `MovementComponent` | `TWeakObjectPtr<UCharacterMovementComponent>` | Invalid until initialized | Protected C++ member; not a `UPROPERTY` | Cached owner movement component used to read feet position and current floor information. A weak pointer is assigned during `BeginPlay`. |
 `DistanceAccumulator` | `double` | `0.f` | Private mutable C++ member; not a `UPROPERTY` | Internal traveled distance accumulated toward the next threshold; excess distance is retained modulo the stride length. |
 `LastBasedPosition` | `FBasedPosition` | Default constructed | Private mutable C++ member; not a `UPROPERTY` | Previous feet location, represented with its movement-base context, used to calculate per-tick travel. |

## Functions

### `ULimenFMODStepAudioComponent`
```cpp
ULimenFMODStepAudioComponent();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Initializes `DistanceBetweenSteps` to `40.f` and the distance accumulator to zero. Enables component ticking, marks its tick as not runnable on any thread, and gives it high tick priority.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the pause-aware base implementation, queries the owner for a `UCharacterMovementComponent`, and stores it as a weak pointer. If the component is valid, initializes `LastBasedPosition` from `GetActorFeetLocationBased()`.

### `TickComponent`
```cpp
virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `DeltaTime`, `TickType`, and `ThisTickFunction` — Unreal component tick arguments passed to the base implementation.
* **Returns:** Nothing.
* **Behavior:** Calls the base tick first. If `ShouldPlayStepAudio()` returns true, finds the event for the current floor material, assigns it to the inherited `Event` property, and calls inherited `Play()`. It then enables component ticking. It does not validate the returned event before calling `Play()`.

### `Activate`
```cpp
virtual void Activate(bool bReset = false) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `bReset` — When true, forces the activation/reset path.
* **Returns:** Nothing.
* **Behavior:** Runs when `bReset` is true or `ShouldActivate()` returns true. Resets accumulated distance, refreshes the based feet position if the movement pointer is valid, enables ticking, sets the active flag, and broadcasts the inherited `OnComponentActivated` delegate with this component and `bReset`. It does not call the base `Activate` implementation.

### `Deactivate`
```cpp
virtual void Deactivate() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Performs its deactivation path when `ShouldActivate()` returns false: calls inherited `Stop()`, disables ticking, clears the active flag, and broadcasts inherited `OnComponentDeactivated`. It does not call the base `Deactivate` implementation.

### `ShouldPlayStepAudio`
```cpp
virtual bool ShouldPlayStepAudio() const;
```
* **Specifiers:** Protected virtual C++ method.
* **Parameters:** None.
* **Returns:** `true` when accumulated feet travel reaches the configured spacing; otherwise `false`.
* **Behavior:** Returns false if the weak movement-component pointer is invalid. Otherwise it measures the distance between the current and previous based feet positions, then updates the previous position. If the current floor is not walkable, or the spacing is non-finite or at most zero, it resets the accumulator and returns false. Otherwise it adds the frame distance; on reaching the threshold, it reduces the accumulator modulo the spacing and returns true, preserving overshoot for the next step.

### `GetFloorMaterial`
```cpp
virtual UPhysicalMaterial* GetFloorMaterial() const;
```
* **Specifiers:** Protected virtual C++ method.
* **Parameters:** None.
* **Returns:** The physical material pointer from the cached movement component's current floor hit; the hit may contain no material and return `nullptr`.
* **Behavior:** Uses `check` to require a valid movement-component pointer, then returns `CurrentFloor.HitResult.PhysMaterial.Get()`.

### `FindFloorMaterialAudio`
```cpp
virtual UFMODEvent* FindFloorMaterialAudio(UPhysicalMaterial* Material) const;
```
* **Specifiers:** Protected virtual C++ method.
* **Parameters:** `Material` — Physical material used to construct the lookup key; may be null.
* **Returns:** The matching entry's `StepsAudio` pointer, or `nullptr` if no mapping is found.
* **Behavior:** Builds a temporary `FLimenFMODStepAudioData` key with the supplied material and searches `SoundSettingsList`. The set key comparison is based on the physical-material pointer.

## Lifecycle & Usage Notes

- The component caches its owner's `UCharacterMovementComponent` in `BeginPlay`. If the owner has none, stride detection returns false; `GetFloorMaterial` itself uses a `check` and should only be called after a successful stride test with a valid movement component.
- A step is tied to walkable-floor state, not elapsed time. Changing `DistanceBetweenSteps` to a non-finite or non-positive value resets progress on the next step check.
- Activate the component to reset its stride accumulator and enable its tick; deactivation stops inherited FMOD playback and disables ticking. Activation notifications use inherited component delegates; this class declares no custom delegates.
- Tick execution is configured not to run on any thread. `TickComponent` reenables component ticking after processing.

## Related
* [Footstep Audio](limen-fmod-system-footstep-audio.md)
* [Quick Start: Footstep Audio](limen-fmod-quickstart-footstep-audio.md)
* [`FLimenFMODStepAudioData`](limen-fmod-api-flimen-fmod-step-audio-data.md)