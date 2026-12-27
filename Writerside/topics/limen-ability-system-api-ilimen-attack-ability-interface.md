# ILimenAttackAbilityInterface

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "Interfaces/LimenAttackAbilityInterface.h"` |
 **Inherits** | No C++ base declared |
 **Reflection** | `UINTERFACE` companion with pure virtual `UFUNCTION`s |

## Purpose & Role

`ILimenAttackAbilityInterface` is the native contract for an attack ability that can report its damage and effective range. Implement it on a native UObject class whose attack behavior should be queried through these two values. The header marks the reflected interface `NotBlueprintable`; the functions themselves are `BlueprintCallable` for use by Blueprint callers on implementing objects.

The interface does not define how damage is applied, how range is measured, or which units either value uses. Those decisions belong to each implementation.

## Properties

This interface declares no properties.

## Functions

### `GetAbilityDamage`

```cpp
virtual float GetAbilityDamage() const = 0;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Abilities")`
* **Returns:** Damage value supplied by the implementing attack ability; no unit, range, or validation is imposed by the interface.
* **Behavior:** Pure virtual contract with no implementation in `LimenAbilitySystem`.

### `GetAbilityRange`

```cpp
virtual float GetAbilityRange() const = 0;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Abilities")`
* **Returns:** Effective range supplied by the implementing attack ability; no unit or validation is imposed by the interface.
* **Behavior:** Pure virtual contract with no implementation in `LimenAbilitySystem`.

## Lifecycle & Usage Notes

Implement both methods on the native class that also declares the paired Unreal interface. Callers must query/cast to the interface before invoking the functions; the interface itself does not store values or own ability instances.

## Related
* [Abilities System](limen-ability-system-system-abilities.md)
* [Quick Start: Abilities](limen-ability-system-quickstart-abilities.md)
* [ULimenAttackAbilityInterface](limen-ability-system-api-ulimen-attack-ability-interface.md)