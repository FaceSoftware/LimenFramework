# ULimenStepAudioComponent

 | |
 :--- | :--- |
 **Module** | `LimenLocomotion` |
 **Header** | `#include "Components/LimenStepAudioComponent.h"` |
 **Inherits** | `UAudioComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenStepAudioComponent` schedules footsteps based on owner movement speed, traces below the owner to find the ground physical material, and selects a sound through `ULimenCharacterMovementAudioData` entries. When current speed reaches `MinimumSilentSpeed`, playback also sends a hearing noise event to the cached AI perception system. It can be attached independently of `ULimenMovementComponent` because it reads a generic `UPawnMovementComponent`.

The component ticks at 32 Hz on the game thread. Each qualifying moving tick calculates delay/volume, refreshes the surface sound and schedules playback if no timer is active. The timer plays the cached sound; end play clears the timer and strong references.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `SoundSettingsList` | `TArray<TSoftObjectPtr<ULimenCharacterMovementAudioData>>` | Empty | `EditDefaultsOnly, Category="Limen"` | Soft references mapping physical materials to step sounds and attenuation. Matching assets are synchronously loaded during lookup. |
| `bPlayIn3DSpace` | `bool` | `true` | `EditDefaultsOnly, Category="Limen"` | When false, `BeginPlay` sets inherited `bAllowSpatialization` to false; when true, the component leaves that inherited setting unchanged. |
| `LineTraceCollisionChannel` | `TEnumAsByte<ECollisionChannel>` | `ECC_Visibility` | `EditDefaultsOnly, Category="Limen"` | Channel for the down trace used to fetch the physical material. |
| `LineTraceTolerance` | `double` | `10.0` | `EditDefaultsOnly, Category="Limen", meta=(ClampMin="0")` | Additional trace distance below the owner's bounds. |
| `StepsSoundDelayBySpeed` | `TMap<double, FVector2D>` | Empty | `EditDefaultsOnly, Category="Limen"` | Maps speed to `(step delay, volume multiplier)`; interpolation searches keys independently of map iteration order. Empty map returns `(0,0)`. |
| `MinimumSilentSpeed` | `double` | `400` | `EditDefaultsOnly, Category="Limen"` | Playback at or above this speed submits an AI hearing event; slower footsteps still play without registering the event. |
| `CurrentAudioData` | `TStrongObjectPtr<const ULimenCharacterMovementAudioData>` | Unset | Private C++ state | Keeps the matched data asset alive for use during playback and noise-range selection. |
| `CurrentPhysicalMaterial` | `TStrongObjectPtr<const UPhysicalMaterial>` | Unset | Private C++ state | Keeps the most recently resolved surface material alive. |
| `CurrentAudio` | `TStrongObjectPtr<USoundBase>` | Unset | Private C++ state | Strong reference to the sound selected for the next step. |
| `StepsTimer` | `FTimerHandle` | Invalid | Private C++ state | World timer handle for delayed step playback. |
| `QueryParams` | `FCollisionQueryParams` | Default constructed | Private C++ state | Ignores the owner and requests physical material in trace results. |
| `OwnerMovement` | `TWeakObjectPtr<UPawnMovementComponent>` | Unset | Private C++ state | Generic movement component providing velocity. |
| `AIPerceptionSystem` | `TWeakObjectPtr<UAIPerceptionSystem>` | Unset | Private C++ state | Optional perception system used to submit hearing events. |
| `CachedAudioDelayAndVolumeLevel` | `FVector2D` | Zero vector | Private C++ state | Most recently stored delay and volume pair. |
| `CachedStepSound` | `TObjectPtr<USoundBase>` | Null | Private `UPROPERTY()` | Declared cache that is not read or assigned by this implementation; selected sound is held in `CurrentAudio` and assigned to inherited `Sound` on playback. |
| `AuthoredAttenuation` | `TObjectPtr<USoundAttenuation>` | Null until `BeginPlay` | Private `UPROPERTY()` | Captures the component's authored attenuation in `BeginPlay`; restored at `EndPlay` and used when the selected audio data has no attenuation. |

## Functions

### `ULimenStepAudioComponent`
```cpp
ULimenStepAudioComponent();
```
* **Specifiers:** C++ only.
* **Behavior:** Enables component ticking at `1.f / 32.f`, disables any-thread ticking, disables parameter updates while playing, permits multiple sound instances, sets spatial-audio flag true, sets trace tolerance to 10, trace channel to visibility, silent threshold to 400, and initializes caches.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override.
* **Behavior:** Calls the base; if `bPlayIn3DSpace` is false, disables inherited spatialization. It captures the authored attenuation, configures the ground trace to ignore the owner and return physical material, caches the owner's `UPawnMovementComponent` if present, and caches the world's AI perception system if available.

### `EndPlay`
```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `EndPlayReason` — forwarded to the base implementation.
* **Behavior:** Calls the base, clears the step timer when the world is available, restores the authored attenuation, resets movement/perception weak pointers, and releases the current audio data, material, and sound strong references.

### `TickComponent`
```cpp
virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
```
* **Specifiers:** C++ override.
* **Parameters:** Standard component tick arguments.
* **Behavior:** Returns before the base tick if cached movement or world is invalid. Otherwise obtains velocity magnitude, the interpolated delay/volume, ground material, and matching sound. Whenever velocity is nonzero, it updates volume; if no step timer is active, it schedules one using the current delay. It also stores the current delay/volume, physical material and sound references on every nonzero-speed tick. An already active timer is not restarted when speed changes, but the next scheduled step uses the latest cached sound.

### `PlayStepAudio`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen")
void PlayStepAudio();
```
* **Specifiers:** `BlueprintCallable, Category="Limen"`.
* **Behavior:** Returns if movement or world is invalid; otherwise assigns the currently cached sound to inherited `Sound`, loads the selected data asset's attenuation if available (or restores the authored attenuation), and calls `Play(0)`. If current speed is at least `MinimumSilentSpeed`, it requests AI noise registration. No physical-material lookup occurs in this method; it uses the cache updated by ticking.

### `GetStepPhysicalMaterial`
```cpp
virtual UPhysicalMaterial* GetStepPhysicalMaterial() const;
```
* **Specifiers:** Protected C++ virtual.
* **Returns:** The physical material from a single trace hit, or null if no physical material was hit.
* **Behavior:** Gets owner bounds, traces from their origin downward by `BoxExtent.Z + LineTraceTolerance` using the configured channel and query params.

### `GetStepAudioDelayAndVolumeLevelForVelocity`
```cpp
virtual FVector2D GetStepAudioDelayAndVolumeLevelForVelocity(const double Velocity) const;
```
* **Specifiers:** Protected C++ virtual.
* **Parameters:** `Velocity` — movement speed used to sample the map.
* **Returns:** `(delay, volume multiplier)`. Returns zero for an empty map; clamps to the nearest end value outside the key range; returns the exact value at an exact key; otherwise linearly interpolates between the nearest lower and upper keys.

### `GetStepSoundToPlay`
```cpp
virtual USoundBase* GetStepSoundToPlay(const UPhysicalMaterial* PhysicalMaterial);
```
* **Specifiers:** Protected C++ virtual.
* **Parameters:** `PhysicalMaterial` — non-null material to match against the configured data assets; implementation asserts non-null.
* **Returns:** The matching data asset's synchronously loaded `StepsAudio`, or null if no entry matches.
* **Behavior:** In editor builds, ensures each configured soft pointer is non-null; skips null entries, synchronously loads each remaining entry, compares its physical material, retains the matching data asset, loads its attenuation, and synchronously loads/returns its sound. When no entry matches, clears `CurrentAudioData` and returns null.

### `RegisterAudioEventForAI`
```cpp
void RegisterAudioEventForAI() const;
```
* **Specifiers:** Private C++ helper.
* **Behavior:** Does nothing if no valid perception system is cached. Otherwise submits an `FAINoiseEvent` at the component location with loudness 1 and default range 1000, replaced by the current audio data's attenuation falloff distance when available.

## Lifecycle & Usage Notes

Attach the component to an actor with a pawn movement component and configure speed-curve entries plus surface data assets. Ground material is traced on each moving tick, and a pending step timer is not reset when speed changes. A missing AI perception system suppresses only hearing events, not audio playback. If a valid trace has no physical material, the cached sound becomes null but `CurrentAudioData` is not cleared in that branch; subsequent playback may therefore use the previous entry's attenuation and noise range. Configure soft references to loadable data assets, materials, sounds, and optional attenuation.

<!-- BUG: When a ground trace has no physical material, TickComponent sets CurrentAudio to null but leaves CurrentAudioData unchanged; PlayStepAudio can then use stale attenuation for the event. -->

## Related
* [Step Audio System](limen-locomotion-system-step-audio.md)
* [Step Audio Quick Start](limen-locomotion-quickstart-step-audio.md)
* [Audio Data Asset](limen-locomotion-api-ulimen-character-movement-audio-data.md)