# ULimenStaminaAttribute

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "Attributes/LimenStaminaAttribute.h"` |
 **Inherits** | `ULimenAttributeBase` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenStaminaAttribute` is a stamina meter intended for gameplay such as `ULimenVariableMovementAbility`. It supplies a full-at-start capacity of 100 and recharges at five units per second through the base attribute tick. It also assigns Limen Storage metadata (`att_stamina`, display name `Stamina`, category `Player`) in its constructor.

The class does not add stamina-specific spend rules or events. Consumption, bounds, freeze handling, replication, recharge delays, and change notifications are inherited from `ULimenAttributeBase`.

## Properties

This class declares no additional public or protected properties. The current/max values, recharge rate, and other settings are inherited from `ULimenAttributeBase`.

## Functions

### `ULimenStaminaAttribute`

```cpp
ULimenStaminaAttribute();
```
* **Specifiers:** `C++ only`
* **Behavior:** Sets maximum and initial values to 100, recharge rate to `5.f`, and storage metadata to development name `att_stamina`, display name `Stamina`, and category `Player`.

### `Initialize`

```cpp
virtual void Initialize(AActor* InOwner) override;
```
* **Specifiers:** `C++ only`
* **Parameters:** The actor that owns this attribute.
* **Behavior:** Forwards directly to `ULimenAttributeBase::Initialize`; it adds no special initialization logic.

## Lifecycle & Usage Notes

Initialize through the owning ability component or use the inherited actor overload. With a positive recharge rate, the base tick recharges on authority while the delay timer is inactive; the configured delay defaults to `[0, 0]`. The value is not available for gameplay use until the ability component has loaded/initialized its attributes.

## Related
* [Attributes System](limen-ability-system-system-attributes.md)
* [Quick Start: Attributes](limen-ability-system-quickstart-attributes.md)
* [ULimenAttributeBase](limen-ability-system-api-ulimen-attribute-base.md)
* [ULimenVariableMovementAbility](limen-ability-system-api-ulimen-variable-movement-ability.md)