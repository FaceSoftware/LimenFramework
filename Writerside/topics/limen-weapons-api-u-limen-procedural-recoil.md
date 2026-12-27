# ULimenProceduralRecoil

 | |
 :--- | :--- |
 **Module** | `LimenWeapons` |
 **Header** | `#include "Recoil/LimenProceduralRecoil.h"` |
 **Inherits** | `ULimenReplicatedUObject` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenProceduralRecoil` builds a random pitch/yaw/roll impulse from configured ranges, accumulates it as a target rotation, and interpolates the controller's view toward that target and back toward neutral. `ALimenWeapon` creates the configured recoil object when play begins and calls it for locally controlled shots; the weapon tick advances its interpolation. The object sends its random seed through a reliable client RPC, while the seed is not registered as a replicated property.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `RecoilSpeed` | `float` | `15.f` | `EditDefaultsOnly, Category="Recoil"` | Interpolation speed for moving the currently applied rotation toward the target. |
 `ReturnSpeed` | `float` | `5.f` | `EditDefaultsOnly, Category="Recoil"` | Positive values interpolate the target rotation back toward zero; zero or negative values leave the target unchanged. |
 `YawRange` | `FFloatRange` | `[0.f, 0.f]` | `EditDefaultsOnly, Category="Recoil"` | Bounded random yaw range sampled for each recoil impulse. |
 `PitchRange` | `FFloatRange` | `[0.f, 0.f]` | `EditDefaultsOnly, Category="Recoil"` | Bounded random pitch range sampled for each recoil impulse. |
 `RollRange` | `FFloatRange` | `[0.f, 0.f]` | `EditDefaultsOnly, Category="Recoil"` | Bounded random roll range sampled for each recoil impulse. |
 `RecoilSeed` | `int32` | Random `FMath::Rand32()` value | Private C++ member; no active replicated-property registration | Seed used to initialize `RandomStream` and passed to the reliable client RPC. |
 `RandomStream` | `FRandomStream` | Default-constructed, then initialized from `RecoilSeed` by `ProcessRecoil` | Private C++ member | Random source used to sample each bounded pitch, yaw, and roll range. |
 `CurrentRecoil` | `FRotator` | `FRotator::ZeroRotator` | Private C++ member | Rotation currently applied through incremental control-rotation updates. |
 `TargetRecoil` | `FRotator` | `FRotator::ZeroRotator` | Private C++ member | Accumulated recoil target approached by `UpdateRecoil` and optionally returned toward zero. |

## Functions

### `ULimenProceduralRecoil`
```cpp
ULimenProceduralRecoil();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Initializes a random seed, recoil/return speeds, zero-valued yaw/pitch/roll ranges, and zero current and target rotations.

### `GetLifetimeReplicatedProps`
```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** C++ override.
* **Parameters:** `OutLifetimeProps` — Unreal's list of lifetime replication registrations.
* **Returns:** No value.
* **Behavior:** Calls the parent implementation and prepares replication parameters, but leaves the `RecoilSeed` lifetime registration commented out. The seed is not replicated as a property by this method.

### `ProcessRecoil`
```cpp
void ProcessRecoil(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon);
```
* **Specifiers:** C++ only.
* **Parameters:** `Controller`, `Pawn`, and `Weapon` — declared context parameters; the implementation does not read them.
* **Returns:** No value.
* **Behavior:** Returns without changing state if any range lacks a lower or upper bound. Otherwise replaces the seed with a random value, invokes the client seed RPC, initializes the local stream, samples one value from each range, and adds the resulting pitch/yaw/roll to `TargetRecoil`. The context parameters are not otherwise read.

### `UpdateRecoil`
```cpp
void UpdateRecoil(AController* Controller, float DeltaSeconds);
```
* **Specifiers:** C++ only.
* **Parameters:** `Controller` — controller whose control rotation receives the incremental recoil; `DeltaSeconds` — interpolation time step.
* **Returns:** No value.
* **Behavior:** Returns if the controller is null. When `ReturnSpeed` is positive, interpolates `TargetRecoil` toward zero; interpolates `CurrentRecoil` toward the target using `RecoilSpeed`; normalizes the difference from the previous current recoil and adds a non-zero delta to the controller's control rotation.

### `ResetRecoil`
```cpp
void ResetRecoil();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Sets current and target recoil rotations to zero without changing a controller's current control rotation.

### `Client_UpdateRecoilSeed`
```cpp
UFUNCTION(Client, Reliable)
void Client_UpdateRecoilSeed(int32 NewSeed);
```
* **Specifiers:** `Client, Reliable` RPC.
* **Parameters:** `NewSeed` — seed to use on the client.
* **Returns:** No value.
* **Behavior:** Network declaration whose generated dispatch calls `Client_UpdateRecoilSeed_Implementation` on the owning client.

### `Client_UpdateRecoilSeed_Implementation`
```cpp
void Client_UpdateRecoilSeed_Implementation(int32 NewSeed);
```
* **Specifiers:** RPC implementation.
* **Parameters:** `NewSeed` — seed received from the server.
* **Returns:** No value.
* **Behavior:** Initializes this object's `RandomStream` from the received seed. The RPC only updates the random stream; control rotation is changed later by `UpdateRecoil`.

## Lifecycle & Usage Notes

The constructor's zero-to-zero ranges are bounded, so the default impulse samples zero offsets until the ranges are configured. `ALimenWeapon::Tick` calls `UpdateRecoil` only when the recoil object exists and the weapon-owner pawn is locally controlled. `ResetRecoil` clears the recoil state but does not reverse any rotation already applied to the controller. `GetLifetimeReplicatedProps` does not register `RecoilSeed`; seed transfer is represented by the client RPC instead.

## Related
* [`ALimenWeapon` API Reference](limen-weapons-api-a-limen-weapon.md)
* [Weapon Firing](limen-weapons-system-weapon-firing.md)