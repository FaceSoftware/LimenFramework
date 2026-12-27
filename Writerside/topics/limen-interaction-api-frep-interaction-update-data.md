# FRepInteractionUpdateData

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/Interaction/LimenInteractionComponent.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

This structure identifies the current interaction target in replicated state. It combines the owning actor with a GUID for the particular `ULimenInteractableComponent`, allowing a receiving client to find the corresponding component even when an actor owns multiple interactables. The GUID is resolved by `ULimenInteractionComponent::OnRep_InteractionUpdateData`.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `InteractableActor` | `TObjectPtr<AActor>` | Null-initialized by default construction | `UPROPERTY()` | Actor containing the target component. |
 `ReplicatedGuid` | `FGuid` | Default `FGuid` | `UPROPERTY()` | Component identifier used to find the matching interactable on the receiving client. |

## Functions

### `FRepInteractionUpdateData()`
```cpp
FRepInteractionUpdateData() = default;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A default-initialized update value.
* **Behavior:** Leaves the actor pointer and GUID at their default values; the interaction component uses a default GUID when there is no current target.

## Lifecycle & Usage Notes

The structure is replicated owner-only inside `ULimenInteractionComponent`. On receipt, the component enumerates the actor's interactable components and checks for a matching GUID; the actor's component layout therefore needs to correspond across the network. The receiver broadcasts its hover delegate with the resolved actor and component; the component can be null when the actor is null or no component matches the GUID.

## Related
* [Interaction Detection](limen-interaction-system-interaction-detection.md)
* [ULimenInteractionComponent](limen-interaction-api-ulimen-interaction-component.md)