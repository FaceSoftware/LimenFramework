# ULimenBatteryAttribute

 | |
 :--- | :--- |
 **Module** | `LimenTools` |
 **Header** | `#include "Attributes/LimenBatteryAttribute.h"` |
 **Inherits** | `ULimenAttributeBase` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenBatteryAttribute` specializes the attribute base with default values for a full battery that does not recharge automatically. `ALimenBattery` creates it as its capacity subobject and invokes its `Initialize()` method during actor construction. The attribute's public header declares no additional properties or operations beyond its constructor; charge operations used by the battery are inherited from `ULimenAttributeBase`.

## Functions

### `ULimenBatteryAttribute`
```cpp
ULimenBatteryAttribute();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets inherited `RechargeRate` to `-1.f` to disable automatic recharge, sets inherited `MaxValue` to `100.f`, and sets inherited `InitialValue` equal to `MaxValue` (therefore `100.f`).

## Lifecycle & Usage Notes

The battery actor creates the attribute as a default subobject, so callers generally obtain it from `ALimenBattery::GetBatteryCapacity()` rather than constructing one separately. The constructor configures the starting and maximum values; `ALimenBattery::OnConstruction()` calls `Initialize()` to initialize the attribute's runtime value. The constructor itself defines no additional API for draining or querying values.

## Related
* [Battery System](limen-tools-system-battery.md)
* [Battery Quick Start](limen-tools-quickstart-battery.md)
* [`ALimenBattery` API](limen-tools-api-a-limen-battery.md)
* [Module Overview](limen-tools-overview.md)