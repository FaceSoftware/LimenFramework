# LimenWeapons

| | |
| :--- | :--- |
| **Plugin** | `LimenInteraction` |
| **Module Type** | `Runtime` |
| **Loading Phase** | `Default` |
| **Public Dependencies** | `Core`, `LimenInteraction`, `AIModule` |
| **Private Dependencies** | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `AIModule`, `Niagara`, `NetCore`, `LimenCore`, `LimenSaveSystem` |
| **Plugin Dependencies** | `LimenCore`, `Niagara` (declared by `LimenInteraction.uplugin`) |

## Overview

`LimenWeapons` provides item-based weapons for LimenFramework. A weapon is an `ALimenItemBase` actor that reads trigger and reload requests, counts ammunition, and hands each shot to a replaceable fire method object. Damage is received by a separate actor component, so anything can be made damageable without knowing about weapons.

The module contains four systems:

* **Weapon Firing** — trigger handling, fire rate, semi-automatic and automatic fire, pickup and drop, and per-shot feedback, including procedural recoil.
* **Ammunition and Reload** — magazine state, infinite ammo policies, inventory-backed reloads, and reload timing.
* **Fire Methods** — what a shot does: hitscan traces, projectile spawning, or your own implementation.
* **Damage** — a damage receiver component and damage type objects that support one-shot and damage-over-time effects.

`FLimenWeaponsModule` is the module entry point. Its `StartupModule` and `ShutdownModule` implementations are empty.

<warning>
<p>Client-side behavior has known gaps, such as a non-replicated owner controller and early stop notifications on observers. Read the replication limitations on each system page before using these weapons in a networked game. The automation tests only exercise a local game world.</p>
</warning>

## Systems

| System | Entry Point | Architecture | Quick Start |
| :--- | :--- | :--- | :--- |
| Weapon Firing | `ALimenWeapon` | [Weapon Firing](limen-weapons-system-weapon-firing.md) | [Fire a weapon](limen-weapons-quickstart-weapon-firing.md) |
| Ammunition and Reload | `ALimenWeapon`, `ALimenAmmo` | [Ammunition and Reload](limen-weapons-system-ammunition-and-reload.md) | [Reload from inventory](limen-weapons-quickstart-ammunition-and-reload.md) |
| Fire Methods | `ULimenWeaponFireMethod` | [Fire Methods](limen-weapons-system-fire-methods.md) | [Choose or write a fire method](limen-weapons-quickstart-fire-methods.md) |
| Damage | `ULimenDamageComponent` | [Damage](limen-weapons-system-damage.md) | [Receive damage](limen-weapons-quickstart-damage.md) |

## Public Types

| Type | Kind | Header | Purpose |
| :--- | :--- | :--- | :--- |
| [`ALimenWeapon`](limen-weapons-api-a-limen-weapon.md) | Actor, derives from `ALimenItemBase` | `Actors/LimenWeapon.h` | Weapon state, firing, and reloading. |
| [`ALimenLineTraceWeapon`](limen-weapons-api-a-limen-line-trace-weapon.md) | Actor, derives from `ALimenWeapon` | `Actors/Weapons/LimenLineTraceWeapon.h` | Weapon preconfigured with the hitscan fire method. |
| [`ALimenAmmo`](limen-weapons-api-a-limen-ammo.md) | Actor, derives from `ALimenItemBase` | `Actors/LimenAmmo.h` | Base class for one round of ammunition. |
| [`FAmmoData`](limen-weapons-api-f-ammo-data.md) | Struct | `Actors/LimenWeapon.h` | Loaded and spare ammo counts. The module does not use it. |
| [`EInfiniteAmmoType`](limen-weapons-api-e-infinite-ammo-type.md) | Enum | `Actors/LimenWeapon.h` | Ammo consumption policy. |
| [`ULimenWeaponFireMethod`](limen-weapons-api-u-limen-weapon-fire-method.md) | `UObject`, derives from `ULimenReplicatedUObject` | `FireMethods/LimenWeaponFireMethod.h` | Base shot implementation. |
| [`ULimenLineTraceFireMethod`](limen-weapons-api-u-limen-line-trace-fire-method.md) | Fire method, not exported | `FireMethods/LimenWeaponFireMethod.h` | Hitscan shots, tracers, and decals. |
| [`ULimenProjectileFireMethod`](limen-weapons-api-u-limen-projectile-fire-method.md) | Fire method | `FireMethods/LimenProjectileFireMethod.h` | Spawns projectile actors. |
| [`ULimenDamageComponent`](limen-weapons-api-u-limen-damage-component.md) | Actor component | `Components/LimenDamageComponent.h` | Queues, processes, and broadcasts damage. |
| [`ULimenDamageType`](limen-weapons-api-u-limen-damage-type.md) | `UObject` | `DamageTypes/LimenDamageType.h` | Per-application damage policy. |
| [`FDamageParameters`](limen-weapons-api-f-damage-parameters.md) | Struct | `DamageTypes/LimenDamageType.h` | Damage value and hit context. |
| [`FDamageInfo`](limen-weapons-api-f-damage-info.md) | Struct | `Components/LimenDamageComponent.h` | Damage source, type, and parameters. |
| [`ULimenProceduralRecoil`](limen-weapons-api-u-limen-procedural-recoil.md) | `UObject`, derives from `ULimenReplicatedUObject` | `Recoil/LimenProceduralRecoil.h` | Randomized view recoil; see [Weapon Firing](limen-weapons-system-weapon-firing.md). |
| [`FLimenWeaponsModule`](limen-weapons-api-f-limen-weapons-module.md) | Module interface | `LimenWeapons.h` | Module entry point. |

## Build Notes

* Public headers include `UObject/LimenReplicatedUObject.h` from `LimenCore` and engine headers, while `LimenCore` and `Engine` are private dependencies of this module. List them in your own `Build.cs`.
* `LimenSaveSystem` is a dependency, but no file in the module includes anything from it.

<!-- TODO: verify which plugin provides LimenSaveSystem; LimenInteraction.uplugin only lists LimenCore and Niagara -->
<!-- TODO: verify the supported engine version; the uplugin declares EngineAssociation 5.3, but ALimenWeapon calls SetNetUpdateFrequency, which appears to require a newer engine -->

## Automation Tests

The module ships development automation tests under `Private/Tests/`, compiled when `WITH_DEV_AUTOMATION_TESTS` is set:

| Test | Covers |
| :--- | :--- |
| `Limen.Weapons.Trigger.SemiAutomatic` | One shot per trigger pull in semi-automatic mode. |
| `Limen.Weapons.Trigger.Automatic` | One shot per cooldown, and one start and stop notification per burst. |
| `Limen.Weapons.Ammo.Bounds` | Initial ammo clamping, consumption limits, and infinite ammo policies. |
| `Limen.Weapons.Ammo.FiniteReload` | Inventory-backed reload, cancellation, partial and instant reloads. |
| `Limen.Weapons.LineTrace.NoAIAndInvalidContext` | Hitscan damage without an AI system, and invalid inputs. |
| `Limen.Weapons.Projectile.IndependentLifetimes` | Per-projectile expiry and cleanup on `Deinitialize`. |
| `Limen.Weapons.Damage.ProcessedPayload` | Damage type and calculation callback processing. |
| `Limen.Weapons.Damage.PersistentAndTeardown` | Damage over several ticks, and `EndPlay`. |
| `Limen.Weapons.Damage.ReentrantCallbacks` | Damage applied from inside damage callbacks. |
| `Limen.Weapons.Damage.WeakCalculationLifetime` | Calculation callbacks on collected or null objects. |

The tests assign the weapon's owner directly. They do not cover pickup, drop, replication, recoil, or reload delegates.
