# UFindClosestDoor

| | |
| :--- | :--- |
| **Module** | `LimenAI` |
| **Header** | `#include "BTTasks/FindClosestDoor.h"` |
| **Inherits** | `UBTTaskNode` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

This Behavior Tree task finds the nearest door among the actors currently reported as interactable by the AI pawn's proximity interaction component. It stores the result in a blackboard object key so another node, such as `UOpenDoor`, can act on it. It does not move the pawn, check door state, or test path reachability.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `DoorActor` | `FBlackboardKeySelector` | Engine-default selector; set in the Behavior Tree | `EditAnywhere, Category = "Blackboard"` | Object key receiving the nearest eligible `ALimenDoorBase`, or `nullptr` when the search reaches the selection step but finds no door. No key filter is added in this class. |

## Functions

### `ExecuteTask`

```cpp
virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `OwnerComp` — Behavior Tree component providing the blackboard, AI controller, and world context.
  * `NodeMemory` — Node memory passed to the base task.
* **Returns:** The base result if it is not `Succeeded`; otherwise returns `Failed` if the blackboard, AI pawn, interaction component, or proximity interaction component is missing/invalid, or if no door is found. Returns `Succeeded` when a closest door is found.
* **Behavior:** Gets the pawn's `ULimenInteractionComponent`, casts it to `ULimenProximityInteractionComponent`, copies its in-range interactable actors, removes invalid and cross-world actors, and asks `ULimenMath::GetClosestActorOfClassTo` for the closest `ALimenDoorBase` to the pawn. It writes the resulting door to `DoorActor.SelectedKeyName`, including `nullptr` when no candidate door is found.

## Lifecycle & Usage Notes

Configure `DoorActor` to an object key in the Behavior Tree. The AI pawn must have a proximity interaction component derived from `ULimenInteractionComponent`; if the first component found by the base-class query is not a proximity interaction component, this task fails. Failures before the closest-door lookup do not clear a previous blackboard value. When the search runs but finds no door, it clears the key by writing `nullptr` and returns `Failed`.

## Related

* [Door Interaction](limen-ai-system-door-interaction.md)
* [Quick Start: Door Interaction](limen-ai-quickstart-door-interaction.md)
* [UOpenDoor](limen-ai-api-uopen-door.md)