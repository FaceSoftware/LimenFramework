# FWalkModifierUpdated

 | |
 :--- | :--- |
 **Module** | `LimenLocomotion` |
 **Header** | `#include "Components/LimenMovementComponent.h"` |
 **Inherits** | None; native multicast delegate type declared by `ULimenMovementComponent` |
 **Reflection** | Plain C++ native multicast delegate (`DECLARE_MULTICAST_DELEGATE_OneParam`) |

## Purpose & Role

`FWalkModifierUpdated` is the event type used by `ULimenMovementComponent::OnWalkModifierChanged`. It notifies C++ listeners when the component changes between normal, slow-walk, and sprint modes after applying the corresponding standing and crouched speed limits. It is not a dynamic/Blueprint multicast delegate.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnWalkModifierChanged` | `FWalkModifierUpdated` | Empty | Public member of `ULimenMovementComponent` | The component's multicast event instance. Bind/unbind using the native delegate API. |

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `FWalkModifierUpdated` | `void(const ULimenMovementComponent::EWalkModifier NewModifier)` | The delegate type accepts one mode argument. Its component instance broadcasts from `OnWalkModeChanged` after an actual mode transition; `SetWalkModifier` does not broadcast when the requested value is already active. |

## Lifecycle & Usage Notes

The delegate belongs to a movement component instance; bind while that component is valid and remove bindings according to the native delegate handle/lifetime rules. The payload is the new mode, not the previous mode.

```cpp
Movement->OnWalkModifierChanged.AddLambda([](ULimenMovementComponent::EWalkModifier NewMode)
{
    // Respond to the newly applied walk mode.
});
```

## Related
* [Movement System](limen-locomotion-system-movement.md)
* [Movement Quick Start](limen-locomotion-quickstart-movement.md)
* [Movement Component](limen-locomotion-api-ulimen-movement-component.md)
* [Walk Modifier Enum](limen-locomotion-api-ewalk-modifier.md)