# EWalkModifier

 | |
 :--- | :--- |
 **Module** | `LimenLocomotion` |
 **Header** | `#include "Components/LimenMovementComponent.h"` |
 **Inherits** | None; nested enum declared by `ULimenMovementComponent` |
 **Reflection** | Plain C++ scoped enum: `ULimenMovementComponent::EWalkModifier` |

## Purpose & Role

`EWalkModifier` names the three speed configurations managed by `ULimenMovementComponent`. The component stores one value at a time, uses it to select standing and crouched maximum speeds, and captures it in client prediction moves. It is a plain C++ enum, not a reflected `UENUM`, so it is used through C++ APIs rather than exposed directly as a Blueprint enum property.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `None` | `EWalkModifier` | N/A | Enum value | Uses the cached unmodified `MaxWalkSpeed` and `MaxWalkSpeedCrouched` values. |
| `SlowWalk` | `EWalkModifier` | N/A | Enum value | Uses `SlowWalkSpeed` and `CrouchSlowWalkSpeed`. |
| `Sprint` | `EWalkModifier` | N/A | Enum value | Uses `SprintSpeed` and `CrouchSprintSpeed`. |

## Lifecycle & Usage Notes

The enum is nested, so qualify it as `ULimenMovementComponent::EWalkModifier`. `SetWalkModifier` ignores a request equal to the current mode; changing it applies speeds and broadcasts the component's `OnWalkModifierChanged` delegate.

```cpp
Movement->SetWalkModifier(ULimenMovementComponent::EWalkModifier::SlowWalk);
```

## Related
* [Movement System](limen-locomotion-system-movement.md)
* [Movement Quick Start](limen-locomotion-quickstart-movement.md)
* [Movement Component](limen-locomotion-api-ulimen-movement-component.md)
* [Walk Modifier Delegate](limen-locomotion-api-fwalk-modifier-updated.md)