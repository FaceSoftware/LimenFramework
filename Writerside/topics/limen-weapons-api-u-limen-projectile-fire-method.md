# ULimenProjectileFireMethod

 | |
 :--- | :--- |
 **Module** | `LimenWeapons` |
 **Header** | `#include "FireMethods/LimenProjectileFireMethod.h"` |
 **Inherits** | `ULimenWeaponFireMethod` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenProjectileFireMethod` implements shots by spawning an actor at the weapon's firing location and direction. It supports authority spawning and an optional client-prediction path, tracks spawned projectiles weakly, and destroys tracked projectiles after the configured free-fall timeout or when the fire method is deinitialized. It does not configure projectile movement, damage, ownership, or replication; those behaviors belong to the selected projectile actor class.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ProjectileClass` | `TSubclassOf<AActor>` | Unset class | `EditDefaultsOnly, Category="Fire Method"` | Actor class spawned per simulated shot; abstract classes are rejected at runtime. |
 `ProjectileMaxFreeFallTime` | `float` | `10.f` | `EditDefaultsOnly, Category="Fire Method"` | Positive finite timeout after which the scheduled projectile is destroyed. |
 `bAllowNonAuthorityPrediction` | `bool` | `false` | `EditDefaultsOnly, Category="Fire Method"` | Allows projectile spawning on a non-authority network-prediction path. The projectile class should account for predicted local duplicates and replication as indicated by the header comment. |

## Functions

### `ULimenProjectileFireMethod`
```cpp
ULimenProjectileFireMethod();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Sets the free-fall timeout to ten seconds and disables non-authority prediction by default.

### `Deinitialize`
```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Clears timers associated with this object when a world is available, destroys all still-valid tracked projectile actors, empties the tracking set, and calls the parent hook.

### `ProcessFire`
```cpp
virtual void ProcessFire(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon, const uint64 ShotsToSimulate) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `Controller`, `Pawn`, and `Weapon` — required valid shot context; `ShotsToSimulate` — number of actors to attempt to spawn.
* **Returns:** No value.
* **Behavior:** Returns for invalid context/world, zero shots, unset or abstract projectile class, or a non-finite/non-positive timeout. It then invokes the base validation hook. It spawns all requested shots when the network proxy has authority, or when non-authority prediction is enabled and `ShouldPerformNetworkPrediction(this)` is true.

### `SetProjectileClass`
```cpp
FORCEINLINE void SetProjectileClass(const TSubclassOf<AActor>& NewProjectileClass);
```
* **Specifiers:** `FORCEINLINE`; C++ only.
* **Parameters:** `NewProjectileClass` — actor class to use for subsequent spawns.
* **Returns:** No value.
* **Behavior:** Replaces `ProjectileClass` directly; this setter performs no validity or abstract-class check.

### `AllowNonAuthorityPrediction`
```cpp
FORCEINLINE void AllowNonAuthorityPrediction(const bool bAllow);
```
* **Specifiers:** `FORCEINLINE`; C++ only.
* **Parameters:** `bAllow` — whether the prediction path may spawn local projectiles.
* **Returns:** No value.
* **Behavior:** Sets `bAllowNonAuthorityPrediction` directly.

## Lifecycle & Usage Notes

Each internal shot asks `Weapon->GetFiringLocationAndDirection` for a transform, spawns one actor, adds its weak reference to the active set, invalidates the member handle, and schedules a weak callback that removes and destroys that projectile after the timeout. `Deinitialize` clears timers associated with this fire-method object and destroys the remaining valid tracked actors.

## Related
* [`ULimenWeaponFireMethod` API Reference](limen-weapons-api-u-limen-weapon-fire-method.md)
* [`ALimenWeapon` API Reference](limen-weapons-api-a-limen-weapon.md)
* [Fire Methods](limen-weapons-system-fire-methods.md)
* [Choose or write a fire method](limen-weapons-quickstart-fire-methods.md)