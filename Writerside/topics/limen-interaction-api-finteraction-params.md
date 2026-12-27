# FInteractionParams

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/Interactable/LimenInteractableComponent.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FInteractionParams` is the replicated context held by an interactable collision component. It identifies the controller and pawn associated with the most recent start or stop notification and records whether the component is in the active-interaction state. `ULimenInteractableComponent` changes it on authority and uses its rep-notify callback to replay the matching event on clients.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Controller` | `TObjectPtr<AController>` | Null-initialized | `UPROPERTY()` | Controller participating in the interaction. |
 `Pawn` | `TObjectPtr<APawn>` | Null-initialized | `UPROPERTY()` | Pawn participating in the interaction. |
 `bIsBeingInteracted` | `bool` | `false` | `UPROPERTY()` | Whether the component is currently in an interaction, set true by `Interact` and false by `StopInteraction`. |

## Functions

No constructors or methods are declared; the structure is aggregate-like reflected state.

## Lifecycle & Usage Notes

The owning component replicates the whole structure with rep-notify. On notification, it calls either `Interact` or `StopInteraction` with the stored controller and pawn, which broadcasts the corresponding local delegate.

## Related
* [Interactables](limen-interaction-system-interactables.md)
* [ULimenInteractableComponent](limen-interaction-api-ulimen-interactable-component.md)