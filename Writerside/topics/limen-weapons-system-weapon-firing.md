# Weapon Firing

| | |
| :--- | :--- |
| **Module** | `LimenWeapons` |
| **Entry Point** | `ALimenWeapon` |
| **Dependencies** | `LimenInteraction` (item base class), `LimenCore` (`NETWORK_PREDICTION`, replicated `UObject`), `AIModule`, `Engine`, `NetCore` (push model) |

## Overview & Problem Solved

This system turns "the player is holding the trigger" into correctly paced shots. `ALimenWeapon` owns the trigger state, the fire-rate cooldown, the semi-automatic rule, and the notifications and recoil around each shot. It does not decide what a shot hits. That is the job of the [fire method](limen-weapons-system-fire-methods.md).

Use `ALimenWeapon` (or `ALimenLineTraceWeapon`) for held weapons that are also inventory items. To hurt something without a weapon, call the [damage system](limen-weapons-system-damage.md) directly.

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ALimenWeapon`](limen-weapons-api-a-limen-weapon.md) | Ticking, replicated, always-relevant item actor that runs the firing state machine. |
| [`ALimenLineTraceWeapon`](limen-weapons-api-a-limen-line-trace-weapon.md) | Same class with `FireMethodClass` set to `ULimenLineTraceFireMethod`. |
| [`ULimenWeaponFireMethod`](limen-weapons-api-u-limen-weapon-fire-method.md) | Object created by the weapon on the server and replicated as a subobject. Executes each shot. |
| `UCameraShakeBase` subclass | Optional per-shot camera feedback, set in `RecoilCameraShakeClass`. |
| [`ULimenProceduralRecoil`](limen-weapons-api-u-limen-procedural-recoil.md) | Optional randomized view recoil, created by the weapon from `RecoilClass`. |

Ownership is held in two private members, set by `PickedUp` and cleared by `Dropped`: `WeaponOwnerController` (weak, not replicated) and `WeaponOwnerPawn` (replicated). Nothing fires without both.

### Configuration

All properties are protected, `EditDefaultsOnly`, and `BlueprintReadOnly`. Set them in a Blueprint child or a C++ constructor.

| Property | Default | Setter | Effect |
| :--- | :--- | :--- | :--- |
| `FireMethodClass` | `ULimenWeaponFireMethod` | — | Soft class of the shot implementation. The default does not trace or spawn anything. |
| `RoundsPerMinute` | `0` | `SetRoundsPerMinute` | Fire rate. At `0` the weapon cannot fire. |
| `bIsAutomatic` | `false` | — | Repeat while the trigger is held. |
| `BaseDamage` | `0` | `SetBaseDamage` | Damage read by the fire method. |
| `DamageType` | `ULimenDamageType` | `SetDamageType` | Damage type read by the fire method. |
| `WeaponRange` | `0` | `SetWeaponRange` | Trace length in world units. |
| `ImpactDamageFalloffMultiplier` | `0` | `SetImpactDamageFalloffMultiplier` | Damage multiplier for each further target along one hitscan shot. |
| `ImpactDistanceFalloffMultiplier` | `1` | `SetDistanceDamageFalloffMultiplier` | Hitscan damage scale at `WeaponRange`, interpolated linearly from `1` at the muzzle. `1` disables range falloff. |
| `bIsSilenced` | `false` | — | Suppresses the AI noise event. |
| `AINoiseEventLoudness` | `0` | `SetAINoiseEventLoudness` | Loudness of the AI noise event. |
| `FireSoundRange` | `5000` | `SetFireSoundRange` | Maximum range of the AI noise event. It does not play audio. |
| `RecoilCameraShakeClass` | None | — | Camera shake started on each shot. |
| `RecoilClass` | None | — | Procedural recoil class, instantiated in `BeginPlay`. An abstract class is ignored. |

Ammunition properties are covered in [Ammunition and Reload](limen-weapons-system-ammunition-and-reload.md).

`SetRoundsPerMinute` ignores non-finite values and clamps negatives to `0`. The other setters store the value unchecked. No setter checks authority, so call them on the server.

## Lifecycle & Data Flow

### Initialization

1. The constructor enables ticking, replication, movement replication, `bAlwaysRelevant`, and the registered subobject list, with a net update frequency of 20 (minimum 5).
2. `BeginPlay` clamps the magazine capacity to at least `0`.
3. On the authority only, it sets the loaded ammo from `InitialAmmo` and loads `FireMethodClass` synchronously. If the class is valid and not abstract, it creates the object with the weapon as outer, calls `Initialize()`, and registers it with `AddReplicatedSubObject`.
4. On every machine, it creates the recoil object if `RecoilClass` is set.
5. In game worlds it raises an `ensureAlways` if `RoundsPerMinute` is negative.

Clients receive the fire method through replication, and `OnRep_FireMethodObject` calls `Initialize()` on their copy.

### Pickup and drop

* `PickedUp(Controller, Pawn)` calls the item base class, stores the controller and pawn, turns off physics simulation on every primitive component, and sets their collision to `QueryAndPhysics`.
* `Dropped(Controller, Pawn)` calls the item base class, turns on physics and collision on every primitive component, clears the owner, discards accumulated recoil, releases the trigger, and stops any reload without broadcasting a cancel.

Both functions are protected. The calls come from the item flow in `LimenInteraction`.

<!-- TODO: verify in the LimenInteraction module who calls PickedUp/Dropped, on which machines, and whether ALimenItemBase sets the actor Owner to the pawn and changes the weapon's network role -->

### Trigger requests

`HoldTrigger()` and `StopHoldingTrigger()` are wrapped in `NETWORK_PREDICTION`:

* On the authority, the state changes locally.
* On an autonomous proxy, it changes locally and is also sent through `Server_SetFireState`.
* On any other client role, nothing happens.

<!-- TODO: verify NETWORK_PREDICTION role handling; the macro is defined in LimenCore -->

Changing the state resets `bIsFiring`. Releasing also resets the consecutive shot counter and stops weapon fire if it was active.

### Each tick

While the trigger is held, `Tick` calls `Fire()`. Otherwise it resets the consecutive shot counter. In both cases, if a recoil object exists and the owner pawn is locally controlled, `Tick` then calls `UpdateRecoil` on it.

`CanFire()` returns `true` only when all of the following hold:

1. A fire method object exists.
2. The owner controller and pawn are valid.
3. `RoundsPerMinute` is finite and above `0`.
4. No reload is in progress.
5. The weapon is automatic, or no shot has been fired since the trigger was released.
6. The cooldown is over.
7. The magazine holds a round, or the policy is `InfiniteBullets`.

When it succeeds, `Fire()` runs in this order:

1. If `bIsFiring` was false, sets it and calls `StartWeaponFire` (multicast from the authority).
2. `DecrementAmmo()`, which may broadcast `OnAmmoUpdated`.
3. `FireMethodObject->ProcessFire(Controller, Pawn, this, 1)`, then increments the consecutive shot counter.
4. `WeaponFired()` (multicast from the authority).
5. Starts a `60 / RoundsPerMinute` second cooldown timer, which ends by broadcasting `OnWeaponCooldownOver`.

When it fails, `Fire()` first checks whether an automatic weapon is only waiting for its cooldown: it has an owner, a fire method, a positive fire rate, ammunition (or `InfiniteBullets`), and is not reloading. In that case it returns and the weapon stays in the firing state. Otherwise it clears `bIsFiring` and calls `StopWeaponFire` if it was firing, and calls `WeaponFiredWithoutAmmo()` if the magazine is empty.

`StartWeaponFire` and `StopWeaponFire` therefore bracket a whole automatic burst on the authority. A semi-automatic weapon gets one start and stop pair per shot.

At most one shot is fired per tick, so frame rate limits and rounds the effective fire rate.

A trigger pulled during the cooldown and kept held fires as soon as the cooldown ends.

### Shot feedback

The default `WeaponFired()`:

1. Starts `RecoilCameraShakeClass` on the player camera manager of the pawn that is the actor's `Owner`, then immediately requests a non-immediate stop (the stop applies only to a locally controlled player). What is visible depends on the shake's blend-out settings.
2. Adds a procedural recoil impulse if a recoil object exists, the owner pawn is locally controlled, and this is not the server's echo of a shot this client already predicted.
3. On the authority, if not silenced and an AI perception system exists, sends an `FAINoiseEvent` to it, with the **weapon actor** as instigator.
4. Broadcasts `OnWeaponFired(this)`.

`StartWeaponFire`, `StopWeaponFire`, and `WeaponFiredWithoutAmmo` are empty.

### Delegates

| Delegate | Signature | When it fires |
| :--- | :--- | :--- |
| `OnWeaponFired` | `FWeaponFireDelegate(ALimenWeapon*)` | From `WeaponFired()`, once per shot on each machine that runs it. |
| `OnWeaponCooldownOver` | `FWeaponFireDelegate(ALimenWeapon*)` | When the fire-rate cooldown ends. |

### Teardown

`EndPlay` clears the weapon's timers, deinitializes, unregisters, and releases the fire method, releases the recoil object, resets the trigger, firing, and reload flags, and clears the owner. `BeginDestroy` deinitializes the fire method if it still exists.

## Decoupling & Extension Points

| Extension point | Kind | Use it to |
| :--- | :--- | :--- |
| `FireMethodClass` | Soft class property | Swap what a shot does. |
| `RecoilClass` | Class property | Choose a `ULimenProceduralRecoil` subclass with its own ranges and speeds. |
| `GetFiringLocationAndDirection` | C++ `virtual`, `BlueprintCallable` | Fire from a muzzle or camera. The default uses the pawn's eye viewpoint. |
| `CanFire` | C++ `virtual` | Add conditions. Call `Super`. |
| `WeaponFired` | C++ `virtual` | Add muzzle flash and sound. Call `Super` to keep the noise event, shake, and delegate. |
| `StartWeaponFire`, `StopWeaponFire` | C++ `virtual` | Start and stop looping effects. See the limitation below. |
| `WeaponFiredWithoutAmmo` | C++ `virtual` | Dry-fire feedback. |
| `PickedUp`, `Dropped` | C++ `virtual` | React to ownership changes. Call `Super`. |

None of these hooks is a `BlueprintNativeEvent`. `HoldTrigger`, `StopHoldingTrigger`, `StartReloading`, and `StopReloading` are not `UFUNCTION`s, so Blueprint needs a C++ wrapper to call them.

### Procedural recoil

`ULimenProceduralRecoil` rotates the controller's view. Its settings are protected and `EditDefaultsOnly`, so change them in a subclass.

| Property | Default | Effect |
| :--- | :--- | :--- |
| `PitchRange` | `0..0` | Random pitch added per shot. Positive values kick the view up. |
| `YawRange` | `0..0` | Random yaw added per shot. |
| `RollRange` | `0..0` | Random roll added per shot. |
| `RecoilSpeed` | `15` | Interpolation speed from the current offset to the target. |
| `ReturnSpeed` | `5` | Interpolation speed of the target back to zero. At `0` or less the offset stays. |

1. `ProcessRecoil` returns silently if any range lacks a bound. Otherwise it picks a new random seed and adds a random rotation from the three ranges to the target offset.
2. `UpdateRecoil` moves the target toward zero, moves the current offset toward the target, and adds only this frame's change to the control rotation. Player look input is preserved, and with a positive `ReturnSpeed` the recoil offset is taken back out.
3. `ResetRecoil` zeroes both offsets without rotating the view. `Dropped` calls it.

The seed is not registered for replication. `ProcessRecoil` runs only for a locally controlled pawn, so each machine generates its own offsets. This includes AI pawns on the server, whose AI controller may overwrite its control rotation.

Procedural recoil is independent of `RecoilCameraShakeClass`; you can use either or both.

## Limitations & Edge Cases

* **Client prediction needs `PickedUp` on the owning client.** The pawn and fire method replicate, but `WeaponOwnerController` does not. Without it, `CanFire()` is false on a client and shots come only from the server.
* **Observers stop firing effects early.** `bIsHoldingTrigger` replicates, so `Tick` also calls `Fire()` on clients that have no owner controller. `CanFire()` fails there, which clears the replicated `bIsFiring` locally and calls `StopWeaponFire` while the server is still firing. Drive observer effects from `OnWeaponFired`.

  <!-- BUG: ALimenWeapon::Tick runs Fire() from replicated bIsHoldingTrigger on clients without an owner controller, which clears bIsFiring and calls StopWeaponFire while the server is still firing -->
* **Client input needs an autonomous weapon.** `HoldTrigger` does nothing on a simulated proxy, and this module never changes the weapon's network role. You may have to route input through your pawn's own server RPC.
* **Predicted shots are reported twice.** A predicting client also receives `Multicast_WeaponFired` for its own shot. Only the procedural recoil is filtered out; `OnWeaponFired` and the camera shake run again.
* **Dry fire repeats.** `WeaponFiredWithoutAmmo` runs every tick while the trigger is held with an empty magazine. Debounce it. A semi-automatic `InfiniteBullets` weapon with an empty magazine also calls it on every tick after its shot, until the trigger is released.
* **Noise is silent by default.** `AINoiseEventLoudness` is `0`. Raise it for AI hearing to react. The instigator is the weapon, which affects team affiliation checks.
* **Unused state.** `bIsNextShotReady` is replicated but never read, and its setter is never called.
* **Server RPCs are not validated.** `Server_SetFireState` accepts any value from the owning client; the server still applies `CanFire()` to every shot.

## Related

* [Quick Start: Weapon Firing](limen-weapons-quickstart-weapon-firing.md)
* [Ammunition and Reload](limen-weapons-system-ammunition-and-reload.md)
* [Fire Methods](limen-weapons-system-fire-methods.md)
* [Module Overview](limen-weapons-overview.md)
