# ULimenDamageType

 | |
 :--- | :--- |
 **Module** | `LimenWeapons` |
 **Header** | `#include "DamageTypes/LimenDamageType.h"` |
 **Inherits** | `UObject` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenDamageType` defines the per-application policy used by `ULimenDamageComponent`. The component creates one object of the selected class for each application, calls its damage-processing hook once per tick, then asks whether that application should continue. Derive a damage type to scale or otherwise calculate each tick and to keep an application active for multiple ticks.

## Properties

This class declares no properties.

## Functions

### `ULimenDamageType`
```cpp
ULimenDamageType();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** The implementation is empty and establishes no additional state.

### `ProcessRawDamage`
```cpp
virtual float ProcessRawDamage(const float DeltaSeconds, const FDamageParameters& DamageParams);
```
* **Specifiers:** C++ virtual method.
* **Parameters:** `DeltaSeconds` — elapsed time passed to this damage tick; `DamageParams` — application input and impact context.
* **Returns:** The damage value to use for this tick.
* **Behavior:** The base implementation returns `DamageParams.DamageValue` unchanged. The component calls this hook only while the runtime damage-type object is valid.

### `ShouldStopApplyingDamage`
```cpp
virtual bool ShouldStopApplyingDamage() const;
```
* **Specifiers:** C++ virtual method.
* **Parameters:** None.
* **Returns:** Whether the component should stop retaining and processing this damage application after its current tick.
* **Behavior:** The base implementation returns `true`, making the default type a one-tick application. Return `false` from a derived type to be queued again for later component ticks.

## Lifecycle & Usage Notes

Instances are created by `ULimenDamageComponent::ApplyDamage` with the component as their outer. The component holds them strongly while active and drops that hold when the application ends or the component ends play. Override the hooks rather than creating or ticking these objects independently.

## Related
* [`FDamageParameters` API Reference](limen-weapons-api-f-damage-parameters.md)
* [`ULimenDamageComponent` API Reference](limen-weapons-api-u-limen-damage-component.md)
* [Damage](limen-weapons-system-damage.md)