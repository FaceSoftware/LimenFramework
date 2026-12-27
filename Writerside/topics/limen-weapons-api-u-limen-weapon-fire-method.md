# ULimenWeaponFireMethod

 | |
 :--- | :--- |
 **Module** | `LimenWeapons` |
 **Header** | `#include "FireMethods/LimenWeaponFireMethod.h"` |
 **Inherits** | `ULimenReplicatedUObject` |
 **Reflection** | `UCLASS(Blueprintable, BlueprintType)` |

## Purpose & Role

`ULimenWeaponFireMethod` is the replaceable strategy object for a weapon's shot behavior. `ALimenWeapon` creates the configured subclass as an object owned by the weapon on authority and calls `Initialize`, `ProcessFire`, and `Deinitialize` over its lifecycle. Implement `ProcessFire` in a subclass to perform hitscan, projectile, or another firing model without changing weapon trigger and ammunition logic.

## Properties

This class declares no properties.

## Functions

### `Initialize`
```cpp
virtual void Initialize();
```
* **Specifiers:** C++ virtual method.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Empty base hook for subclasses to initialize their runtime resources.

### `Deinitialize`
```cpp
virtual void Deinitialize();
```
* **Specifiers:** C++ virtual method.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Empty base hook for subclasses to release resources created during initialization.

### `ProcessFire`
```cpp
virtual void ProcessFire(AController* InController, APawn* InPawn, ALimenWeapon* InWeapon, uint64 InShotsToSimulate);
```
* **Specifiers:** C++ virtual method.
* **Parameters:** `InController` — weapon controller; `InPawn` — weapon-owning pawn; `InWeapon` — firing weapon; `InShotsToSimulate` — positive number of shots to model.
* **Returns:** No value.
* **Behavior:** Base implementation asserts that the weapon has authority or the controller is a local player controller, asserts all three object pointers are non-null, and asserts the shot count is positive. It does not itself produce a shot; derived implementations should validate runtime inputs before using them and call the base method when preserving these checks.

## Lifecycle & Usage Notes

Fire-method instances are owned by their weapon, not by the class asset. Weapon teardown calls `Deinitialize`; implementations with timers, spawned actors, effects, or tick state should release those resources there. The base class uses `ULimenReplicatedUObject`, but replication behavior is specific to the derived implementation and its owning weapon.

## Related
* [`ULimenLineTraceFireMethod` API Reference](limen-weapons-api-u-limen-line-trace-fire-method.md)
* [`ULimenProjectileFireMethod` API Reference](limen-weapons-api-u-limen-projectile-fire-method.md)
* [`ALimenWeapon` API Reference](limen-weapons-api-a-limen-weapon.md)
* [Fire Methods](limen-weapons-system-fire-methods.md)
* [Choose or write a fire method](limen-weapons-quickstart-fire-methods.md)