# FDamageParameters

 | |
 :--- | :--- |
 **Module** | `LimenWeapons` |
 **Header** | `#include "DamageTypes/LimenDamageType.h"` |
 **Inherits** | Plain C++ struct |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FDamageParameters` is the damage-value and impact-context payload passed from a weapon's fire method to a damageable actor's `ULimenDamageComponent`. A damage type can inspect the original payload during processing, and the component places the processed value into a copy before broadcasting each tick. The hit component is weakly referenced so the payload does not keep a struck component alive.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `DamageValue` | `float` | `0` | `BlueprintReadOnly` | Raw damage amount supplied by the caller; a damage type may transform it per tick. |
 `HitComponent` | `TWeakObjectPtr<UPrimitiveComponent>` | Empty weak pointer | `BlueprintReadOnly` | Component struck, if the application came from a hit. |
 `HitBoneName` | `FName` | `NAME_None` (default-constructed) | `BlueprintReadOnly` | Name of the struck bone, or none if no bone applies. |
 `DamageDirection` | `FRotator` | `FRotator::ZeroRotator` | `BlueprintReadOnly` | World-space direction associated with the damage. |

## Functions

### `FDamageParameters`
```cpp
FDamageParameters() = default;
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Uses the in-class defaults shown above; it performs no additional processing.

## Lifecycle & Usage Notes

The struct is copied by the const-reference `ApplyDamage` overload or moved by its rvalue-reference overload. Each damage tick creates another copy, replaces `DamageValue` with the damage type's result and optional component-calculation result, and includes that processed copy in the damage event.

## Related
* [`ULimenDamageType` API Reference](limen-weapons-api-u-limen-damage-type.md)
* [`ULimenDamageComponent` API Reference](limen-weapons-api-u-limen-damage-component.md)
* [Damage](limen-weapons-system-damage.md)