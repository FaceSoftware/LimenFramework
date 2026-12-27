# FDamageInfo

 | |
 :--- | :--- |
 **Module** | `LimenWeapons` |
 **Header** | `#include "Components/LimenDamageComponent.h"` |
 **Inherits** | Plain C++ struct |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FDamageInfo` carries the source attribution, damage-type class/instance, and parameters for one active damage application. `ULimenDamageComponent` queues this record, retains the runtime damage-type object while processing is active, and broadcasts a processed record after each authority-side tick. The actor/controller/type instance references are weak; the owning component's strong-object array supplies the runtime damage type's lifetime.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Instigator` | `TWeakObjectPtr<AController>` | Empty weak pointer | `BlueprintReadOnly` | Controller credited with applying the damage. |
 `Causer` | `TWeakObjectPtr<AActor>` | Empty weak pointer | `BlueprintReadOnly` | Actor that directly caused the damage. |
 `DamageTypeClass` | `TSubclassOf<ULimenDamageType>` | Unset class | `BlueprintReadOnly` | Class used to construct and evaluate this damage application. |
 `DamageParameters` | `FDamageParameters` | Default-constructed | `BlueprintReadOnly` | Raw input or per-tick processed damage and hit context. |
 `DamageType` | `TWeakObjectPtr<ULimenDamageType>` | Empty weak pointer | C++ member; no `UPROPERTY` | Runtime type object while this application is active. The component separately holds it strongly. |

## Lifecycle & Usage Notes

There are no declared methods. The type instance may be removed from the component's strong-reference collection when `ShouldStopApplyingDamage()` returns true, or when the component ends play; do not retain this record as ownership of the runtime object.

## Related
* [`ULimenDamageComponent` API Reference](limen-weapons-api-u-limen-damage-component.md)
* [`FDamageParameters` API Reference](limen-weapons-api-f-damage-parameters.md)
* [Damage](limen-weapons-system-damage.md)