# Fire Methods

| | |
| :--- | :--- |
| **Module** | `LimenWeapons` |
| **Entry Point** | `ULimenWeaponFireMethod` |
| **Dependencies** | `LimenCore` (`ULimenReplicatedUObject`, replication helpers, logging), `Niagara` (tracers), `AIModule` (damage events), `Engine` |

## Overview & Problem Solved

A fire method defines what happens when a weapon fires. It is a separate `UObject` so that pacing and ammunition stay in the weapon while hitscan, projectile, or custom behavior can be swapped with one class property.

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ULimenWeaponFireMethod`](limen-weapons-api-u-limen-weapon-fire-method.md) | Base class, `Blueprintable`. `Initialize` and `Deinitialize` are empty; `ProcessFire` only asserts its inputs. |
| [`ULimenLineTraceFireMethod`](limen-weapons-api-u-limen-line-trace-fire-method.md) | Hitscan with damage, AI damage events, tracers, and bullet hole decals. Also an `FTickableGameObject` that moves tracers. |
| [`ULimenProjectileFireMethod`](limen-weapons-api-u-limen-projectile-fire-method.md) | Spawns an actor per shot and destroys it after a maximum lifetime. |
| [`ALimenWeapon::FireMethodClass`](limen-weapons-api-a-limen-weapon.md) | Selects the implementation. |

`ProcessFire`, `Initialize`, and `Deinitialize` are C++ virtuals and not Blueprint events. A Blueprint child of a fire method can change default values, but not the shot logic.

`ULimenLineTraceFireMethod` is declared without `LIMENWEAPONS_API`. In modular builds, other modules cannot reliably subclass it in C++ or call its `StaticClass()`. Configure it through a Blueprint child.

<!-- BUG: ULimenLineTraceFireMethod is declared in a public header without LIMENWEAPONS_API -->

## Lifecycle & Data Flow

### Initialization and teardown

1. In `BeginPlay`, the authority creates the object with the weapon as outer, calls `Initialize()`, and registers it as a replicated subobject.
2. Clients receive it through `FireMethodObject`, and `OnRep_FireMethodObject` calls `Initialize()` on their copy.
3. The weapon calls `ProcessFire(Controller, Pawn, Weapon, 1)` once per shot.
4. `EndPlay` calls `Deinitialize()`, unregisters, and releases the object.

The base `ProcessFire` asserts that either the weapon has authority or the controller is a local player controller, that controller, pawn, and weapon are non-null, and that the shot count is above `0`. Validate your inputs before calling `Super`.

### Hitscan

`ULimenLineTraceFireMethod::ProcessFire` returns early on invalid input or when the weapon cannot provide a firing location. Otherwise:

1. Traces from the firing location for `GetWeaponRange()` units with `LineTraceMultiByChannel`, using complex collision on `TraceChannel` and the trace tag `WeaponBullet`. The weapon and its owner are passed to `AddIgnoredSourceObject`.
2. For each hit actor, once per actor, that has a `ULimenDamageComponent`:
   * Starts from the weapon's base damage, reduced by earlier targets.
   * If the range is above `0`, scales it by `Lerp(1, DistanceFalloff, Clamp(HitDistance / Range, 0, 1))`, where `DistanceFalloff` is `GetDistanceDamageFalloffMultiplier()`.
   * Calls `ApplyDamage` with the controller, the weapon as causer, the weapon's damage type, the bone, the component, and a direction pointing **from the impact back to the shooter**.
   * Reports an `FAIDamageEvent` to AI perception if available, with the weapon as instigator and the damage value before damage type processing.
   * Multiplies the damage for the next target by `ImpactDamageFalloffMultiplier`.
3. If the last hit component is a static mesh and a decal material is set, multicasts a decal at that point.
4. If a tracer system is set, multicasts a tracer ending at the first blocking hit, or at the end of the trace.
5. In debug mode, draws the ray and logs the hit counts.

A multi trace returns overlaps up to the first blocking hit. Penetration and falloff therefore only apply to targets that *overlap* the trace channel. With the default multiplier of `0`, targets after the first receive a damage application of `0`.

For a shot count `N` above `1` (not used by `ALimenWeapon`), the damage for a target before range falloff is `D × (1 − F^N) / (1 − F)`, or `D × N` when `F` is `1`.

<!-- TODO: verify that AddIgnoredSourceObject excludes the weapon and its owner from the trace; it is a different API from AddIgnoredActor -->

| Property | Default | Category | Description |
| :--- | :--- | :--- | :--- |
| `TraceChannel` | `ECC_Visibility` | Collision | Channel used for the trace. |
| `bDebugMode` | `false` | Debug | Draws and logs shots. |
| `BulletHoleDecalMaterial` | None | VFX | Decal material. No decals without it. |
| `DecalSize` | `(5, 5, 5)` | VFX | Decal extent. |
| `DecalLifetime` | `10` s | VFX | Decal lifetime. |
| `BulletTracer` | None | VFX | Niagara system. No tracers without it. |
| `BulletTracerSpeed` | `5000` | VFX | Tracer speed in units per second. |
| `TracerLifetimeSeconds` | `0.5` s | VFX | Time before a tracer is destroyed. |

All are protected and `EditDefaultsOnly`.

**Tracers.** The multicast does nothing if the weapon cannot provide a firing location. Otherwise it spawns the system there without auto destroy, pointing at the end point. `Tick` moves it toward that point, without overshooting, and destroys it on arrival or after `TracerLifetimeSeconds`. The first tick does not move it. The object ticks only while tracers exist, not while paused and not in the editor. `Deinitialize` destroys any remaining tracers.

### Projectile

`ULimenProjectileFireMethod::ProcessFire` returns early on invalid input, an unset or abstract `ProjectileClass`, or a lifetime that is non-finite or not above `0`. It spawns when the network proxy actor (the weapon) has authority, or when `bAllowNonAuthorityPrediction` is set and `ShouldPerformNetworkPrediction` returns `true`.

<!-- TODO: verify ShouldPerformNetworkPrediction and GetNetworkProxyActor behavior; both come from LimenCore -->

Each shot spawns `ProjectileClass` at the firing location and rotation, tracks it weakly, and starts its own expiry timer. On expiry a still-valid projectile is destroyed, whatever it is doing. `Deinitialize` clears the timers and destroys every tracked projectile, so destroying the weapon removes its projectiles.

| Property | Default | Description |
| :--- | :--- | :--- |
| `ProjectileClass` | None | Actor to spawn. `SetProjectileClass` sets it from C++. |
| `ProjectileMaxFreeFallTime` | `10` s | Maximum lifetime. |
| `bAllowNonAuthorityPrediction` | `false` | Also spawn on a predicting client. Set with `AllowNonAuthorityPrediction`. |

The method does **not** move the projectile or apply damage. The projectile class must do both. It is spawned without an `Owner` or `Instigator` and is not given the weapon's damage values.

If prediction is allowed, the projectile class should not replicate, or the client sees two. Otherwise it should replicate.

## Decoupling & Extension Points

* **New behavior:** subclass `ULimenWeaponFireMethod` and override `ProcessFire`. Override `Initialize` and `Deinitialize` to manage resources.
* **Selection:** assign `FireMethodClass` on the weapon.
* **Aim:** override `ALimenWeapon::GetFiringLocationAndDirection`; both built-in methods use it.
* **Projectile damage:** the spawn helper is private and not virtual. To pass an owner or damage data to projectiles, write your own fire method that spawns them.
* **RPCs:** fire methods can declare RPCs, routed through the weapon. See [Replication Helpers](limen-core-system-replication.md).

## Limitations & Edge Cases

* **Effects are unreliable.** Tracer and decal multicasts can be dropped.

  <!-- TODO: verify at runtime that clients receive the tracer and decal multicasts; the automation tests run without networking -->

* **Predicted effects can double.** A predicting client runs `ProcessFire` itself and also receives the server's tracer and decal multicasts.
* **Damage needs the component.** Actors without `ULimenDamageComponent` receive nothing, including no engine `TakeDamage` call.
* **Tracer components are raw pointers.** They are not `UPROPERTY`-tracked.
* **Expired entries linger.** A projectile that destroys itself leaves a stale weak reference in the tracking set until `Deinitialize`.
* **Game thread only.**

## Related

* [Quick Start: Fire Methods](limen-weapons-quickstart-fire-methods.md)
* [Weapon Firing](limen-weapons-system-weapon-firing.md)
* [Damage](limen-weapons-system-damage.md)
* [Module Overview](limen-weapons-overview.md)
