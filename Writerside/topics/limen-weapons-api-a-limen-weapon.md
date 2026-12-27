# ALimenWeapon

 | |
 :--- | :--- |
 **Module** | `LimenWeapons` |
 **Header** | `#include "Actors/LimenWeapon.h"` |
 **Inherits** | `ALimenItemBase` |
 **Reflection** | `UCLASS(Blueprintable, BlueprintType)` |

## Purpose & Role

`ALimenWeapon` is the base item actor for weapon firing and ammunition. It tracks trigger state, fire cadence, loaded rounds, and reload state; delegates the simulated shot to a configured `ULimenWeaponFireMethod`; and exposes pickup/drop hooks and Blueprint-assignable feedback events. The base actor does not itself specify whether a shot is hitscan or a projectile. Configure a fire-method subclass, damage type, ammo policy, and weapon parameters on a subclass or instance.

The actor replicates selected weapon parameters and runtime firing/ammo state. Fire-method creation occurs on authority at `BeginPlay`; firing and reload requests use local prediction plus server RPCs, while feedback is sent through multicast RPCs. The damage-type policy is separate: the weapon passes its class and hit data to a damage component through its fire method.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnAmmoUpdated` | `FAmmoUpdateDelegate` | Unbound delegate | `BlueprintAssignable` | Broadcast with loaded ammo after a local ammo mutation, reload transfer, or replicated ammo update. |
 `OnWeaponReload` | `FWeaponReload` | Unbound delegate | `BlueprintAssignable` | Broadcast with this weapon and reload duration when reload-start feedback runs. |
 `OnWeaponReloadCanceled` | `FWeaponReload` | Unbound delegate | `BlueprintAssignable` | Broadcast with this weapon and configured reload duration when reload-cancel feedback runs. |
 `OnWeaponFired` | `FWeaponFireDelegate` | Unbound delegate | `BlueprintAssignable` | Broadcast with this weapon for each processed shot. |
 `OnWeaponCooldownOver` | `FWeaponFireDelegate` | Unbound delegate | `BlueprintAssignable` | Broadcast with this weapon when the cadence cooldown completes. |
 `FireMethodClass` | `TSoftClassPtr<ULimenWeaponFireMethod>` | `ULimenWeaponFireMethod::StaticClass()` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters"` | Soft class synchronously loaded on authority at play start, then instantiated as the weapon's fire-method object. |
 `DamageType` | `TSubclassOf<ULimenDamageType>` | `ULimenDamageType::StaticClass()` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters"` | Damage policy class passed by a fire method to a hit actor's damage component. |
 `BaseDamage` | `float` | `0.f` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0"), Replicated` | Base damage amount used by a shot. The trace fire method reads it when forming hit damage. |
 `RoundsPerMinute` | `float` | `0.f` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0"), Replicated` | Configured firing cadence; `CanFire` rejects non-finite or non-positive values. |
 `MagazineCapacity` | `int32` | Not explicitly assigned in the constructor; clamped to at least zero at `BeginPlay` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="1"), Replicated` | Maximum loaded ammunition. |
 `ReloadTimeInSeconds` | `float` | `0.f` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0"), Replicated` | Delay before the reload transfer; invalid or non-positive durations cause an immediate transfer. |
 `bIsAutomatic` | `bool` | `false` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", Replicated` | Allows repeated shots while trigger input remains held. |
 `CompatibleAmmo` | `TSubclassOf<ALimenAmmo>` | Not explicitly assigned in the constructor | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters"` | Inventory item class accepted for magazine replenishment in finite-ammo mode. |
 `InitialAmmo` | `int32` | `0` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0")` | Loaded rounds assigned at `BeginPlay`, clamped to the magazine capacity. |
 `WeaponRange` | `float` | `0.f` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0"), Replicated` | Maximum trace distance consumed by the line-trace fire method. |
 `ImpactDamageFalloffMultiplier` | `float` | `0.f` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0", ClampMax="1"), Replicated` | Multiplier used by the line-trace method when calculating damage across simulated shots and successive damageable hits. |
 `ImpactDistanceFalloffMultiplier` | `float` | `1.f` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0", ClampMax="1"), Replicated` | Multiplier blended from full damage at the trace origin to the configured value at maximum weapon range by `ULimenLineTraceFireMethod`. |
 `FireSoundRange` | `float` | `5000.f` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0"), Replicated` | Radius passed to the AI noise event emitted by an unsilenced authority-side shot. |
 `AINoiseEventLoudness` | `float` | `0.f` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0"), Replicated` | Loudness passed to the AI noise event emitted by an unsilenced authority-side shot. |
 `RecoilCameraShakeClass` | `TSubclassOf<UCameraShakeBase>` | Not explicitly assigned in the constructor | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters"` | Camera shake class started by `WeaponFired`; the base implementation also calls its stop routine immediately afterward. |
 `bIsSilenced` | `bool` | `false` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", Replicated` | Suppresses the authority-side AI noise event when true. |
 `InfiniteAmmoType` | `EInfiniteAmmoType` | `EInfiniteAmmoType::Disabled` | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", Replicated` | Controls magazine consumption and whether reload consumes inventory ammo. |
 `RecoilClass` | `TSubclassOf<ULimenProceduralRecoil>` | Unset by default | `EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters"` | A valid non-abstract class is instantiated at `BeginPlay`; locally controlled shots call its `ProcessRecoil`, and `Tick` advances the resulting view rotation. |
 `bIsHoldingTrigger` | `bool` | `false` | `Replicated` (private) | Replicated trigger-held state that drives `Tick` firing. |
 `bIsFireRateCooldownOver` | `bool` | `true` | `Replicated` (private) | Whether the fire-rate timer permits a new shot. |
 `bIsFiring` | `bool` | `false` | `Replicated` (private) | Current firing-feedback state. |
 `bIsReloading` | `bool` | `false` | `Replicated` (private) | Whether the reload timer is active. |
 `bIsNextShotReady` | `bool` | `true` | `Replicated` (private) | Internal readiness flag; `SetNextShotReady` sets it, but current firing logic does not read it. |
 `CurrentAmmo` | `int32` | `0` | `ReplicatedUsing=OnRep_CurrentAmmo, BlueprintReadOnly, meta=(AllowPrivateAccess=true)` (private) | Current magazine rounds; initialized from `InitialAmmo` and magazine capacity at play start. |
 `FireMethodObject` | `TObjectPtr<ULimenWeaponFireMethod>` | Null until authority-side initialization | `Replicated` (private) | Runtime fire-method object created from `FireMethodClass`. |
 `RecoilObject` | `TObjectPtr<ULimenProceduralRecoil>` | Null until `BeginPlay` creates it from a valid `RecoilClass` | `Transient` (private) | Per-weapon recoil object updated while its owner pawn is locally controlled. |
 `WeaponOwnerPawn` | `TObjectPtr<APawn>` | Null until picked up | `Replicated` (private; not registered in `GetLifetimeReplicatedProps`) | Pawn used for firing viewpoint and inventory lookup. The property is marked replicated in the header, but this class does not register it for replication. |
 `CooldownTimer`, `ReloadTimer` | `FTimerHandle` | Invalid | Private C++ members | Manage cadence cooldown and reload completion. |
 `RecoilCameraShakePtr` | `TWeakObjectPtr<UCameraShakeBase>` | Empty weak pointer | Private C++ member | Weak reference to the camera shake started for the current firing feedback. |
 `ShotsInARow` | `int32` | `0` | Private C++ member | Counts shots in the current trigger-held sequence; prevents repeated semi-automatic shots until trigger release. |
 `WeaponOwnerController` | `TWeakObjectPtr<AController>` | Empty weak pointer | Private C++ member | Controller credited to the fire method; populated on pickup and reset on drop/end play. |

## Functions

### `ALimenWeapon`
```cpp
explicit ALimenWeapon(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** `InObjectInitializer` — Unreal object initializer passed to the parent constructor.
* **Returns:** No value.
* **Behavior:** Enables ticking, actor replication, always-relevant replication, and replicated movement; sets network update frequencies; selects the base fire method and damage type; and initializes configured defaults and runtime state documented above.

### `GetLifetimeReplicatedProps`
```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** C++ override.
* **Parameters:** `OutLifetimeProps` — Unreal's lifetime-property output array.
* **Returns:** No value.
* **Behavior:** Calls the parent implementation and registers the selected replicated weapon parameters, runtime trigger/fire/reload/readiness flags, loaded ammo, and fire-method object using `REPNOTIFY_OnChanged` parameters. Although `WeaponOwnerPawn` is declared with `UPROPERTY(Replicated)`, it is not included in these registrations.

### `Tick`
```cpp
virtual void Tick(float DeltaSeconds) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `DeltaSeconds` — elapsed frame time passed to the recoil update when recoil is active.
* **Returns:** No value.
* **Behavior:** Calls the parent tick, then attempts `Fire()` each frame while the trigger is held; when it is not held, resets the semi-automatic shot counter. If a recoil object and owner pawn exist and the pawn is locally controlled, updates recoil using the pawn's controller and `DeltaSeconds`.

### `BeginDestroy`
```cpp
virtual void BeginDestroy() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Calls the parent and deinitializes the fire-method object if it still exists.

### `EndPlay`
```cpp
virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `EndPlayReason` — Unreal's end-play reason.
* **Returns:** No value.
* **Behavior:** Clears this actor's world timers, deinitializes and clears the fire-method object, resets firing/reload/trigger and owner state, then calls the parent implementation.

### `HoldTrigger`
```cpp
void HoldTrigger();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Uses the network-prediction macro to set the local firing state and request the same change from the server.

### `StopHoldingTrigger`
```cpp
void StopHoldingTrigger();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Uses the network-prediction macro to clear trigger state locally and request the change from the server; releasing also resets the shot sequence.

### `StartReloading`
```cpp
void StartReloading();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Uses the network-prediction macro to request a reload-state transition locally and on the server. The internal transition checks `CanReload` before starting.

### `StopReloading`
```cpp
void StopReloading();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Uses the network-prediction macro to cancel reload locally and request the same server transition; an inactive reload is unchanged.

### `IsFiring`
```cpp
UFUNCTION(BlueprintCallable)
bool IsFiring() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Current `bIsFiring` state.
* **Behavior:** Reads the firing state flag.

### `IsHoldingTrigger`
```cpp
UFUNCTION(BlueprintCallable)
bool IsHoldingTrigger() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Current `bIsHoldingTrigger` state.
* **Behavior:** Reads the trigger-held state flag.

### `IsReloading`
```cpp
UFUNCTION(BlueprintCallable)
bool IsReloading() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Current `bIsReloading` state.
* **Behavior:** Reads the reload state flag.

### `CanReload`
```cpp
UFUNCTION(BlueprintCallable)
virtual bool CanReload() const;
```
* **Specifiers:** `BlueprintCallable`, C++ virtual.
* **Parameters:** None.
* **Returns:** `true` when the weapon is not already reloading, capacity is positive, the magazine is not full, and either ammo is infinite or the owner's inventory contains a compatible ammo item.
* **Behavior:** Looks for `ULimenInventoryComponent` on `WeaponOwnerPawn` in finite-ammo mode; returns false if pawn, compatible class, inventory, or matching item is unavailable.

### `CanFire`
```cpp
UFUNCTION(BlueprintCallable)
virtual bool CanFire() const;
```
* **Specifiers:** `BlueprintCallable`, C++ virtual.
* **Parameters:** None.
* **Returns:** Whether firing is currently allowed.
* **Behavior:** Requires a fire-method instance, valid owner controller and pawn, finite positive RPM, no active reload, an elapsed cadence cooldown, and (for semi-automatic weapons) no prior shot in the current held-trigger sequence. `InfiniteBullets` bypasses the loaded-ammo requirement; other policies require `CurrentAmmo > 0`. It does not itself require that the trigger be held.

### `GetCompatibleAmmo`
```cpp
UFUNCTION(BlueprintCallable)
TSubclassOf<ALimenAmmo> GetCompatibleAmmo() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Configured compatible ammo class, possibly unset.
* **Behavior:** Returns `CompatibleAmmo` without modification.

### `GetCurrentAmmo`
```cpp
UFUNCTION(BlueprintCallable)
int32 GetCurrentAmmo() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Current loaded round count.
* **Behavior:** Returns `CurrentAmmo`.

### `GetAmmoCountUntilFull`
```cpp
UFUNCTION(BlueprintCallable)
int32 GetAmmoCountUntilFull() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** `MagazineCapacity - CurrentAmmo`.
* **Behavior:** Checks that magazine capacity is at least the current ammo count before calculating the difference.

### `GetRoundsPerMinute`
```cpp
UFUNCTION(BlueprintCallable)
float GetRoundsPerMinute() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Configured rounds per minute.
* **Behavior:** Returns `RoundsPerMinute`.

### `SetRoundsPerMinute`
```cpp
UFUNCTION(BlueprintCallable)
void SetRoundsPerMinute(const float NewValue);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `NewValue` — requested cadence.
* **Returns:** No value.
* **Behavior:** Ignores non-finite or unchanged values; otherwise clamps to at least zero, stores the result, and marks the replicated property dirty.

### `GetReloadTime`
```cpp
UFUNCTION(BlueprintCallable)
float GetReloadTime() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Configured reload duration in seconds.
* **Behavior:** Returns `ReloadTimeInSeconds`.

### `SetReloadTime`
```cpp
UFUNCTION(BlueprintCallable)
void SetReloadTime(const float NewValue);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `NewValue` — reload duration in seconds.
* **Returns:** No value.
* **Behavior:** Stores the value and marks it dirty for replication without validating it. A non-finite or non-positive duration completes immediately when the reload timer is started.

### `GetBaseDamage`
```cpp
UFUNCTION(BlueprintCallable)
float GetBaseDamage() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Configured base damage.
* **Behavior:** Returns `BaseDamage`.

### `SetBaseDamage`
```cpp
UFUNCTION(BlueprintCallable)
void SetBaseDamage(const float NewValue);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `NewValue` — new base damage amount.
* **Returns:** No value.
* **Behavior:** Stores the value and marks it dirty for replication without runtime validation or clamping.

### `GetWeaponRange`
```cpp
UFUNCTION(BlueprintCallable)
float GetWeaponRange() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Configured maximum range.
* **Behavior:** Returns `WeaponRange`.

### `SetWeaponRange`
```cpp
UFUNCTION(BlueprintCallable)
void SetWeaponRange(const float NewValue);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `NewValue` — new maximum range.
* **Returns:** No value.
* **Behavior:** Stores the value and marks it dirty for replication without runtime validation or clamping.

### `GetDamageType`
```cpp
UFUNCTION(BlueprintCallable)
TSubclassOf<ULimenDamageType> GetDamageType() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Configured damage type class.
* **Behavior:** Returns `DamageType`.

### `SetDamageType`
```cpp
UFUNCTION(BlueprintCallable)
void SetDamageType(const TSubclassOf<ULimenDamageType>& NewValue);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `NewValue` — damage type class to use.
* **Returns:** No value.
* **Behavior:** Assigns the class. This setter does not mark a property dirty for replication.

### `GetImpactDamageFalloffMultiplier`
```cpp
UFUNCTION(BlueprintCallable)
float GetImpactDamageFalloffMultiplier() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** `ImpactDamageFalloffMultiplier`.
* **Behavior:** Returns the impact falloff setting.

### `SetImpactDamageFalloffMultiplier`
```cpp
UFUNCTION(BlueprintCallable)
void SetImpactDamageFalloffMultiplier(const float NewValue);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `NewValue` — multiplier to store.
* **Returns:** No value.
* **Behavior:** Stores the value and marks it dirty for replication; runtime code does not clamp it to the metadata's 0–1 range.

### `GetDistanceDamageFalloffMultiplier`
```cpp
UFUNCTION(BlueprintCallable)
float GetDistanceDamageFalloffMultiplier() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** `ImpactDistanceFalloffMultiplier`.
* **Behavior:** Returns the configured distance-falloff setting.

### `SetDistanceDamageFalloffMultiplier`
```cpp
UFUNCTION(BlueprintCallable)
void SetDistanceDamageFalloffMultiplier(const float NewValue);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `NewValue` — multiplier to store.
* **Returns:** No value.
* **Behavior:** Stores the value and marks it dirty for replication; runtime code does not clamp it to the metadata's 0–1 range.

### `GetAINoiseEventLoudness`
```cpp
UFUNCTION(BlueprintCallable)
float GetAINoiseEventLoudness() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Loudness used for the AI noise event.
* **Behavior:** Returns `AINoiseEventLoudness`.

### `SetAINoiseEventLoudness`
```cpp
UFUNCTION(BlueprintCallable)
void SetAINoiseEventLoudness(const float NewValue);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `NewValue` — new event loudness.
* **Returns:** No value.
* **Behavior:** Stores the value and marks it dirty for replication without runtime validation.

### `GetFireSoundRange`
```cpp
UFUNCTION(BlueprintCallable)
float GetFireSoundRange() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Range used for the AI noise event.
* **Behavior:** Returns `FireSoundRange`.

### `SetFireSoundRange`
```cpp
UFUNCTION(BlueprintCallable)
void SetFireSoundRange(const float NewValue);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `NewValue` — new event range.
* **Returns:** No value.
* **Behavior:** Stores the value and marks it dirty for replication without runtime validation.

### `GetInfiniteAmmoType`
```cpp
UFUNCTION(BlueprintCallable)
EInfiniteAmmoType GetInfiniteAmmoType() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Current ammunition policy.
* **Behavior:** Returns `InfiniteAmmoType`.

### `SetInfiniteAmmoType`
```cpp
UFUNCTION(BlueprintCallable)
void SetInfiniteAmmoType(const EInfiniteAmmoType NewValue);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `NewValue` — ammunition policy.
* **Returns:** No value.
* **Behavior:** Assigns the policy and marks the replicated property dirty.

### `GetFiringLocationAndDirection`
```cpp
UFUNCTION(BlueprintCallable)
virtual bool GetFiringLocationAndDirection(FVector& OutLocation, FRotator& OutDirection) const;
```
* **Specifiers:** `BlueprintCallable`, C++ virtual.
* **Parameters:** `OutLocation` — receives the view origin; `OutDirection` — receives the view rotation.
* **Returns:** `false` when no weapon-owner pawn has been assigned; otherwise `true`.
* **Behavior:** Reads `WeaponOwnerPawn->GetActorEyesViewPoint` and copies its location and rotation to the outputs. Override to change a weapon's firing transform.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Calls the parent, clamps magazine capacity to zero or greater and initial loaded rounds to capacity, and marks ammo dirty. On authority, synchronously loads a non-abstract fire-method class, constructs its object with this weapon as outer, and calls `Initialize`. In game worlds it also ensures RPM is not negative or negative zero.

### `Dropped`
```cpp
virtual void Dropped(AController* InController, APawn* InPawn) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `InController`, `InPawn` — previous owner context passed through to the parent item hook.
* **Returns:** No value.
* **Behavior:** Calls the parent; enables query-and-physics collision and physics simulation on every primitive component; clears the weapon owner references; stops trigger firing; and stops the reload timer.

### `PickedUp`
```cpp
virtual void PickedUp(AController* InController, APawn* InPawn) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `InController` — controller credited for firing; `InPawn` — owning pawn.
* **Returns:** No value.
* **Behavior:** Calls the parent, stores controller and pawn, disables physics simulation on primitive components, and enables query-and-physics collision.

### `ReloadStart`
```cpp
virtual void ReloadStart();
```
* **Specifiers:** C++ virtual method.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Broadcasts `OnWeaponReload` with this weapon and `GetReloadTime()`.

### `ReloadCancelled`
```cpp
virtual void ReloadCancelled();
```
* **Specifiers:** C++ virtual method.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Broadcasts `OnWeaponReloadCanceled` with this weapon and `ReloadTimeInSeconds`.

### `WeaponFired`
```cpp
virtual void WeaponFired();
```
* **Specifiers:** C++ virtual method.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Calls the camera-shake start and stop hooks, emits an AI noise event on authority when not silenced and an AI perception system is available, then broadcasts `OnWeaponFired`.

### `WeaponFiredWithoutAmmo`
```cpp
virtual void WeaponFiredWithoutAmmo();
```
* **Specifiers:** C++ virtual method.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Empty base hook invoked by `Fire` when the weapon has no loaded ammo and cannot fire; subclasses may supply dry-fire feedback.

### `StartWeaponFire`
```cpp
virtual void StartWeaponFire();
```
* **Specifiers:** C++ virtual method.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Empty base hook called when firing feedback transitions to active.

### `StopWeaponFire`
```cpp
virtual void StopWeaponFire();
```
* **Specifiers:** C++ virtual method.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Empty base hook called when firing feedback transitions to inactive.

### `DecrementAmmo`
```cpp
virtual void DecrementAmmo(const int Value = 1);
```
* **Specifiers:** C++ virtual method.
* **Parameters:** `Value` — number of rounds to consume; values less than or equal to zero are ignored.
* **Returns:** No value.
* **Behavior:** In `Disabled` and `InfiniteMagazines` modes subtracts the value with a floor of zero, marks ammo dirty, and broadcasts `OnAmmoUpdated`. In `InfiniteBullets` mode it leaves ammo unchanged and emits no ammo event.

### `Fire`
```cpp
virtual void Fire();
```
* **Specifiers:** C++ virtual method.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** If `CanFire` fails, clears active firing feedback when needed and invokes the dry-fire hook when ammo is empty. Otherwise starts firing feedback if not already active, decrements ammo as required, calls the fire-method object for one simulated shot, increments the semi-auto sequence count, broadcasts shot feedback, and starts or completes the fire-rate cooldown. Repeated calls while trigger is held are driven by `Tick`.

### `Reload`
```cpp
UFUNCTION()
virtual void Reload();
```
* **Specifiers:** `UFUNCTION()`; C++ virtual.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Fills the magazine immediately for either infinite-ammo policy. In finite mode, requests up to the magazine deficit from the owner's inventory using `CompatibleAmmo`, increments the loaded count, and destroys the transferred ammo item actors. It broadcasts `OnAmmoUpdated` after the transfer attempt.

### `OnRep_CurrentAmmo`
```cpp
UFUNCTION()
virtual void OnRep_CurrentAmmo();
```
* **Specifiers:** `UFUNCTION()`; C++ virtual replication notification.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Broadcasts `OnAmmoUpdated` with the newly replicated loaded count.

### `HandleWeaponCooldown`
```cpp
void HandleWeaponCooldown();
```
* **Specifiers:** Private C++ timer callback.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Marks the fire-rate cooldown complete and broadcasts `OnWeaponCooldownOver`.

### `SetNextShotReady`
```cpp
void SetNextShotReady();
```
* **Specifiers:** Private C++ method.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Sets `bIsNextShotReady` to true and marks it dirty for replication. Current firing checks do not read this flag.

### `StartReloadTimer`
```cpp
void StartReloadTimer();
```
* **Specifiers:** Private C++ method.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Marks reloading active and schedules `ReloadInternal` after `ReloadTimeInSeconds`; for non-finite or non-positive durations it calls `ReloadInternal` immediately.

### `StopReloadTimer`
```cpp
void StopReloadTimer();
```
* **Specifiers:** Private C++ method.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Clears the reload state and timer.

### `ReloadInternal`
```cpp
void ReloadInternal();
```
* **Specifiers:** Private C++ timer callback.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Calls virtual `Reload` to transfer ammunition and then stops the reload timer/state.

### `StartFireCameraShake`
```cpp
virtual void StartFireCameraShake();
```
* **Specifiers:** Private C++ virtual method.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Returns if no shake class, owner pawn, or player controller exists. Stops any currently active tracked shake before starting a new shake on the owner's player camera manager.

### `StopFireCameraShake`
```cpp
virtual void StopFireCameraShake();
```
* **Specifiers:** Private C++ virtual method.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** If a tracked shake is valid, stops it only when the owner pawn is player-controlled and locally controlled and its player controller has an active shake.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnAmmoUpdated` | `FAmmoUpdateDelegate(const int CurrentAmmo)` | After finite ammo decrement, every reload transfer attempt, or `OnRep_CurrentAmmo`; no broadcast is made when `InfiniteBullets` skips decrement. |
 `OnWeaponReload` | `FWeaponReload(ALimenWeapon* Weapon, const float ReloadTime)` | `ReloadStart` runs from the reload-start multicast; the multicast suppresses this feedback for the locally controlled owner pawn. |
 `OnWeaponReloadCanceled` | `FWeaponReload(ALimenWeapon* Weapon, const float ReloadTime)` | `ReloadCancelled` runs after an active reload is canceled; the multicast suppresses feedback for the locally controlled owner pawn. |
 `OnWeaponFired` | `FWeaponFireDelegate(ALimenWeapon* Weapon)` | `WeaponFired` runs for each accepted shot, on authority multicast or local predicted execution. |
 `OnWeaponCooldownOver` | `FWeaponFireDelegate(ALimenWeapon* Weapon)` | The cadence timer expires, or the cooldown handler is invoked immediately for a near-zero computed interval. |

## Lifecycle & Usage Notes

The weapon starts ticking and replicating in its constructor. On `BeginPlay`, magazine values are normalized and the authority loads/initializes the configured fire method. Pickup assigns the firing controller and pawn; drop clears both and stops active firing/reload state. `EndPlay` clears world timers and deinitializes the fire method, and `BeginDestroy` deinitializes it if it remains.

The trigger path runs `Fire` from `Tick` while held. Semi-automatic mode allows only one shot per held-trigger sequence; automatic mode can fire again when the cooldown elapses. In finite-ammo reloads, spare ammo is obtained from the pawn's `ULimenInventoryComponent`; `CanReload` requires at least one matching item before starting. Null/abstract fire method classes are not instantiated at `BeginPlay`.

The private reliable server RPC implementations dispatch to the local fire/reload state helpers. Reliable reload multicasts invoke the reload hooks on clients except the locally controlled owner pawn; unreliable firing multicasts invoke `StartWeaponFire`, `StopWeaponFire`, or `WeaponFired` on their recipients. The state helpers avoid duplicate trigger transitions, reject reload starts that fail `CanReload`, and cancel an active reload by stopping its timer before sending cancellation feedback.

`ULimenLineTraceFireMethod` applies `ImpactDistanceFalloffMultiplier` by interpolating from full damage at the trace origin to the configured multiplier at maximum weapon range. `RecoilClass` is instantiated when the class is valid and non-abstract: `WeaponFired` requests an impulse on the locally controlled owner, and `Tick` updates the accumulated recoil. Camera feedback in `WeaponFired` calls `StartFireCameraShake` followed immediately by `StopFireCameraShake`.

<!-- BUG: WeaponOwnerPawn is marked UPROPERTY(Replicated) but is not registered in GetLifetimeReplicatedProps, so this actor does not replicate that owner-pawn reference through its declared lifetime properties. -->

## Related
* [Weapon Firing](limen-weapons-system-weapon-firing.md)
* [Fire a weapon](limen-weapons-quickstart-weapon-firing.md)
* [Ammunition and Reload](limen-weapons-system-ammunition-and-reload.md)
* [`EInfiniteAmmoType` API Reference](limen-weapons-api-e-infinite-ammo-type.md)
* [`ULimenWeaponFireMethod` API Reference](limen-weapons-api-u-limen-weapon-fire-method.md)
* [`ULimenProceduralRecoil` API Reference](limen-weapons-api-u-limen-procedural-recoil.md)