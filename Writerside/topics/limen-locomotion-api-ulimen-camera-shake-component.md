# ULimenCameraShakeComponent

 | |
 :--- | :--- |
 **Module** | `LimenLocomotion` |
 **Header** | `#include "Components/LimenCameraShakeComponent.h"` |
 **Inherits** | `UCameraShakeSourceComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenCameraShakeComponent` starts a configured camera shake from its source and adjusts the running instance's scale according to the owning pawn's movement speed. It reads velocity through a generic `UPawnMovementComponent`, not specifically `ULimenMovementComponent`. The shake starts/stops in step with component activation, and its scale is refreshed on tick when speed changes.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `SlowestSpeedScale` | `FPair` | Default initialized | `EditAnywhere, Category="Limen"` | `B` is the lower clamp for the scale. The implementation does not read `A`. |
| `FastestSpeedScale` | `FPair` | Default initialized | `EditAnywhere, Category="Limen"` | `A` must exceed `KINDA_SMALL_NUMBER` for updates to be calculated; `B` is used as the scale multiplier and upper clamp. |
| `CameraShakePtr` | `TObjectPtr<UCameraShakeBase>` | Null | Protected `UPROPERTY()` | The running shake instance returned by the owning player camera manager. |
| `PerlinNoisePattern` | `TObjectPtr<UPerlinNoiseCameraShakePattern>` | Null | Private `UPROPERTY()` | Cached when the active instance has a Perlin root pattern; the current implementation does not subsequently modify it. |
| `WaveOscillatorPattern` | `TObjectPtr<UWaveOscillatorCameraShakePattern>` | Null | Private `UPROPERTY()` | Cached when the active instance has a wave oscillator root pattern; the current implementation does not subsequently modify it. |
| `MovementComponent` | `TWeakObjectPtr<UPawnMovementComponent>` | Unset | Private C++ state | Weak reference resolved from the owner in `BeginPlay`. |
| `VelocityPtr` | `const FVector*` | `nullptr` | Private C++ state | Pointer to the cached movement component's `Velocity`, assigned in `BeginPlay`; `GetSpeed` also checks that the weak movement-component reference remains valid before reading it. |
| `CachedSpeed` | `float` | `0` | Private C++ state | Last speed used for scale update; activation sets it to `-1.f` to request an update. |

## Functions

### `ULimenCameraShakeComponent`
```cpp
explicit ULimenCameraShakeComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ only.
* **Parameters:** `ObjectInitializer` — forwarded to the source component base.
* **Behavior:** Enables ticking at `1.f / 64.f` seconds (64 Hz), disables ticking while paused, enables concurrent ticking, enables auto-activation, and initializes shake and velocity caches.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override.
* **Behavior:** Calls the base, finds the owner's first `UPawnMovementComponent`, stores a pointer to its velocity only when that weak reference is valid, then invokes `Activate(true)` if already active or `Deactivate()` otherwise. Without a movement component, speed is unavailable and tick updates are skipped.

### `TickComponent`
```cpp
virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
```
* **Specifiers:** C++ override.
* **Parameters:** Standard component tick arguments.
* **Behavior:** Calls the base and reads speed through `GetSpeed`. When speed differs from the cache and a shake exists, it updates scale only if `FastestSpeedScale.A > KINDA_SMALL_NUMBER`: computes `speed * FastestSpeedScale.B / FastestSpeedScale.A`, clamps first to the upper value `FastestSpeedScale.B` then to the lower value `SlowestSpeedScale.B`, assigns `CameraShakePtr->ShakeScale`, and stores the speed. If the fastest reference speed is not positive enough, the scale is unchanged.

### `Activate`
```cpp
virtual void Activate(bool bReset) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `bReset` — forwarded to `Super::Activate`.
* **Behavior:** Casts the owner to `APawn`, safely resolves a player controller, and when its camera manager exists, stops/destroys any previous instance and starts `CameraShake` from this source in camera-local play space at scale 1. It caches the root pattern if it is Perlin or wave oscillator, resets cached speed to -1, then calls the base activation. If the owner/controller/camera manager is not of the required type, no shake instance is started, but base activation still runs.

### `Deactivate`
```cpp
virtual void Deactivate() override;
```
* **Specifiers:** C++ override.
* **Behavior:** If a stored shake exists and is active, it attempts to stop it through the owner's player camera manager when available, conditionally destroys and clears the instance, then calls the base deactivation. An already inactive stored instance is not cleared by the conditional branch.

### `GetSpeed`
```cpp
TOptional<const float> GetSpeed() const;
```
* **Specifiers:** Protected C++ helper.
* **Returns:** An unset optional if `VelocityPtr` is null or the cached weak movement-component reference is invalid; otherwise the velocity vector's length.
* **Behavior:** Checks both the raw pointer and weak component before reading velocity.

## Lifecycle & Usage Notes

Attach the component to a pawn with a movement component and configure the inherited `CameraShake` source asset plus the speed/scale pairs. It is configured for a 64 Hz tick, does not tick while paused, and allows concurrent ticking; if there is no movement component, it safely has no speed to apply. Activation requires an owning player controller and camera manager to create an instance; AI-controlled pawns without a player camera manager will not start the shake. The cached Perlin and wave pattern pointers are assigned for matching root patterns but are not otherwise used in this implementation.

## Related
* [Camera Shake System](limen-locomotion-system-camera-shake.md)
* [Camera Shake Quick Start](limen-locomotion-quickstart-camera-shake.md)