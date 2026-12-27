# ULimenHealthAttribute

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "Attributes/LimenHealthAttribute.h"` |
 **Inherits** | `ULimenAttributeBase` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenHealthAttribute` is the module's ready-made health meter. It specializes `ULimenAttributeBase` with a zero minimum inherited from the base, a maximum of 100, an initial current value of 100, and no automatic recharge. It inherits the base's bounded modification methods, replication of current value/maximum/recharge rate, tick contract, freezing options, and attribute delegates.

Use it as a component-configured attribute when a conventional full-at-start health meter is sufficient; derive a different attribute class or configure a base-derived attribute when the range or recharge behavior differs.

## Properties

This class declares no additional public or protected properties. Its health values are inherited from `ULimenAttributeBase`.

## Functions

### `ULimenHealthAttribute`

```cpp
ULimenHealthAttribute();
```
* **Specifiers:** `C++ only`
* **Behavior:** Sets `RechargeRate` to zero, `MaxValue` to 100, and `InitialValue` to 100. Current value is assigned from `InitialValue` during initialization.

## Lifecycle & Usage Notes

The component instantiates and initializes this class using the same lifecycle as other attributes. Call the inherited accessors and mutation methods after component readiness; value changes follow `ULimenAttributeBase` authority, clamping, delegate, and replication behavior. This class adds no special death handling or health-specific events.

## Related
* [Attributes System](limen-ability-system-system-attributes.md)
* [Quick Start: Attributes](limen-ability-system-quickstart-attributes.md)
* [ULimenAttributeBase](limen-ability-system-api-ulimen-attribute-base.md)