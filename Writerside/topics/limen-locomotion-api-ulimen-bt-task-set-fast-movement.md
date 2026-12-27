# ULimenBTTask_SetFastMovement

 | |
 :--- | :--- |
 **Module** | `LimenLocomotion` |
 **Header** | `#include "BTTasks/LimenBTTask_SetFastMovement.h"` |
 **Inherits** | `UBTTaskNode` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenBTTask_SetFastMovement` is a Behavior Tree task that sets sprint mode on the controlled pawn's `ULimenMovementComponent`. It gives AI behavior trees a one-shot action for enabling or disabling fast movement; it does not continuously enforce sprint after execution. It belongs to the movement system and requires an AI controller, a controlled pawn, and the Limen movement component.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Activate` | `FValueOrBBKey_Bool` | Defined by its value-or-blackboard-key type | `EditAnywhere` | Boolean selector evaluated by `ExecuteTask`: either its literal value or the configured blackboard boolean according to the helper's setup. True enables sprint; false selects normal mode. |

## Functions

### `ExecuteTask`
```cpp
virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `OwnerComp` — Behavior Tree component used to resolve the AI controller and read the boolean; `NodeMemory` — forwarded to the parent implementation and otherwise unused here.
* **Returns:** Returns the parent's result if it is not `Succeeded`; otherwise returns `Failed` if the owner is not an `AAIController`, it has no pawn, or the pawn has no `ULimenMovementComponent`. Returns `Succeeded` after setting sprint when all are present.
* **Behavior:** Calls `Super::ExecuteTask` first, resolves the controller's pawn and component, evaluates `Activate.GetValue(OwnerComp)`, and calls `SetSprintMode` with that result.

## Lifecycle & Usage Notes

Add the task to a Behavior Tree and configure `Activate` as a literal or blackboard-backed value. A false value calls `SetSprintMode(false)`, which selects `EWalkModifier::None` rather than restoring any previous slow-walk mode. Ensure the pawn actually uses `ULimenMovementComponent`; otherwise this task reports failure.

## Related
* [Movement System](limen-locomotion-system-movement.md)
* [Movement Quick Start](limen-locomotion-quickstart-movement.md)
* [Movement Component](limen-locomotion-api-ulimen-movement-component.md)