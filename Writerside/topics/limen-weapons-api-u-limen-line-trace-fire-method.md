# ULimenLineTraceFireMethod

 | |
 :--- | :--- |
 **Module** | `LimenWeapons` |
 **Header** | `#include "FireMethods/LimenWeaponFireMethod.h"` |
 **Inherits** | `ULimenWeaponFireMethod`, `FTickableGameObject` |
 **Reflection** | `UCLASS()` (class is not marked with `LIMENWEAPONS_API`) |

## Purpose & Role

`ULimenLineTraceFireMethod` implements a hitscan shot using a multi-trace on its configured collision channel. It skips the weapon and its owner, applies damage to each distinct hit actor that has `ULimenDamageComponent`, reports AI damage when an AI perception system is available, and optionally creates decals and Niagara tracer effects. The class also implements conditional ticking to advance active tracer components. `ALimenLineTraceWeapon` selects it by default.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `bDebugMode` | `bool` | `false` | `EditDefaultsOnly, Category="Debug"` | Enables a red trace line and a log with hit and damageable-actor counts. |
 `TraceChannel` | `TEnumAsByte<ECollisionChannel>` | `ECC_Visibility` | `EditDefaultsOnly, Category="Collision"` | Collision channel used for the shot's multi-trace. |
 `BulletHoleDecalMaterial` | `TObjectPtr<UMaterialInterface>` | Unset | `EditDefaultsOnly, Category="VFX"` | Material for an impact decal; a decal is only attempted for the last trace hit when it is on a static mesh component. |
 `BulletTracer` | `TObjectPtr<UNiagaraSystem>` | Unset | `EditDefaultsOnly, Category="VFX"` | Niagara system used for the spawned tracer component. |
 `BulletTracerSpeed` | `float` | `5000.f` | `EditDefaultsOnly, Category="VFX"` | World-space speed used by `Tick` to move an active tracer. |
 `TracerLifetimeSeconds` | `float` | `0.5f` | `EditDefaultsOnly, Category="VFX"` | Lifetime threshold after which `Tick` destroys the tracer. |
 `DecalSize` | `FVector` | `FVector(5.f)` | `EditDefaultsOnly, Category="VFX"` | Dimensions passed to `SpawnDecalAtLocation`. |
 `DecalLifetime` | `float` | `10.f` | `EditDefaultsOnly, Category="VFX", meta=(Units=seconds)` | Lifetime passed to `SpawnDecalAtLocation`. |

## Functions

### `ULimenLineTraceFireMethod`
```cpp
ULimenLineTraceFireMethod();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Sets default trace, debug, decal, and tracer values listed above, and initializes `FTickableGameObject` with ticking disabled.

### `Initialize`
```cpp
virtual void Initialize() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Calls the base hook and enables conditional tickability.

### `Deinitialize`
```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Calls the base hook, destroys each still-valid tracer component, clears the tracer array, and disables tickability.

### `ProcessFire`
```cpp
virtual void ProcessFire(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon, const uint64 ShotsToSimulate) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `Controller` — damage instigator; `Pawn` — firing pawn; `Weapon` — source and weapon configuration; `ShotsToSimulate` — number of shots represented by this call.
* **Returns:** No value.
* **Behavior:** Returns for invalid objects/world or a zero shot count, then invokes the base validation hook. It obtains the weapon's firing view, traces from that point to `WeaponRange`, and ignores the weapon and owner. For each distinct actor with a damage component, it builds hit context and calculates damage across `ShotsToSimulate` using a geometric series based on `ImpactDamageFalloffMultiplier`, then calls `ApplyDamage` with the weapon's type. If available, AI perception receives a damage event. A decal is multicast for the final hit only when it is on a static mesh component and a decal material is set; a tracer is multicast when a Niagara system is set. Debug mode draws the full trace and logs hit counts.

### `Tick`
```cpp
virtual void Tick(float DeltaTime) override;
```
* **Specifiers:** `FTickableGameObject` override.
* **Parameters:** `DeltaTime` — elapsed frame time.
* **Returns:** No value.
* **Behavior:** Ignores non-finite or negative deltas. Iterates backward over tracers, removes invalid components, advances valid components in their stored direction by speed times delta, and destroys/removes components once their accumulated lifetime reaches `TracerLifetimeSeconds`. The first tick after spawn only advances the lifetime accumulator.

### `GetTickableTickType`
```cpp
virtual ETickableTickType GetTickableTickType() const override;
```
* **Specifiers:** `FTickableGameObject` override.
* **Parameters:** None.
* **Returns:** `ETickableTickType::Conditional`.
* **Behavior:** Reports conditional tick policy.

### `IsTickable`
```cpp
virtual bool IsTickable() const override;
```
* **Specifiers:** `FTickableGameObject` override.
* **Parameters:** None.
* **Returns:** `true` when this is not the class default object and the tracer array is non-empty.
* **Behavior:** Prevents idle or class-default-object ticking.

### `GetStatId`
```cpp
virtual TStatId GetStatId() const override;
```
* **Specifiers:** `FTickableGameObject` override.
* **Parameters:** None.
* **Returns:** The cycle-stat identifier for `ULimenLineTraceFireMethod` in `STATGROUP_Tickables`.
* **Behavior:** Supplies Unreal's tick profiling identifier.

### `IsTickableWhenPaused`
```cpp
virtual bool IsTickableWhenPaused() const override;
```
* **Specifiers:** `FTickableGameObject` override.
* **Parameters:** None.
* **Returns:** `false`.
* **Behavior:** Disallows tracer ticking while paused.

### `IsTickableInEditor`
```cpp
virtual bool IsTickableInEditor() const override;
```
* **Specifiers:** `FTickableGameObject` override.
* **Parameters:** None.
* **Returns:** `false`.
* **Behavior:** Disallows editor ticking.

### `GetTickableGameObjectWorld`
```cpp
virtual UWorld* GetTickableGameObjectWorld() const override;
```
* **Specifiers:** `FTickableGameObject` override.
* **Parameters:** None.
* **Returns:** `GetWorld()` for this object.
* **Behavior:** Associates conditional ticking with this object's world.

## Lifecycle & Usage Notes

`ALimenWeapon` creates and initializes the fire-method object when the authority-side weapon enters play. The owning weapon deinitializes it during teardown; deinitialization also clears locally tracked tracer components. The multicast tracer and decal functions are internal RPC handlers declared private in the header.

The tracer multicast uses `End` to calculate the direction and remaining distance from the current firing location. `Tick` advances the Niagara component toward that endpoint, stopping when it reaches the distance or when `TracerLifetimeSeconds` expires; a short lifetime can therefore remove the visual before it reaches the endpoint.

## Related
* [`ULimenWeaponFireMethod` API Reference](limen-weapons-api-u-limen-weapon-fire-method.md)
* [`ALimenLineTraceWeapon` API Reference](limen-weapons-api-a-limen-line-trace-weapon.md)
* [`ULimenDamageComponent` API Reference](limen-weapons-api-u-limen-damage-component.md)
* [Fire Methods](limen-weapons-system-fire-methods.md)
* [Choose or write a fire method](limen-weapons-quickstart-fire-methods.md)