# ALimenLineTraceWeapon

 | |
 :--- | :--- |
 **Module** | `LimenWeapons` |
 **Header** | `#include "Actors/Weapons/LimenLineTraceWeapon.h"` |
 **Inherits** | `ALimenWeapon` |
 **Reflection** | `UCLASS(Blueprintable, BlueprintType)` |

## Purpose & Role

`ALimenLineTraceWeapon` is a weapon preset for hitscan firing. It reuses all weapon ammunition, trigger, reload, and ownership behavior, but selects `ULimenLineTraceFireMethod` as its fire-method class in its constructor. Use it as a ready-made base for weapons whose shots should be resolved through collision traces rather than spawned projectile actors.

## Properties

This class declares no additional properties; weapon configuration is inherited from [`ALimenWeapon`](limen-weapons-api-a-limen-weapon.md).

## Functions

### `ALimenLineTraceWeapon`
```cpp
explicit ALimenLineTraceWeapon(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** `InObjectInitializer` — Unreal object initializer passed to the parent constructor.
* **Returns:** No value.
* **Behavior:** Runs the `ALimenWeapon` constructor, then assigns `ULimenLineTraceFireMethod::StaticClass()` to `FireMethodClass`.

## Lifecycle & Usage Notes

The parent weapon synchronously loads and instantiates the configured fire-method class during authority-side `BeginPlay`. The line-trace fire method resolves hits on that authority path and also handles its declared network-prediction path; this preset does not add separate firing logic.

## Related
* [Weapon Firing](limen-weapons-system-weapon-firing.md)
* [Fire a weapon](limen-weapons-quickstart-weapon-firing.md)
* [`ALimenWeapon` API Reference](limen-weapons-api-a-limen-weapon.md)