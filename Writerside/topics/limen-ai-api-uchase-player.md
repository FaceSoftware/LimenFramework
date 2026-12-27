# UChasePlayer

| | |
| :--- | :--- |
| **Module** | `LimenAI` |
| **Header** | `#include "BTTasks/ChasePlayer.h"` |
| **Inherits** | `UBTTaskNode` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

This Behavior Tree task requests that its owning AI controller move its pawn toward a player pawn selected by player index. It does not use a blackboard target or perception check. Add decorators or other tree logic when the chase should depend on sight, range, or other conditions.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `PlayerId` | `uint32` | `0` | `EditAnywhere` | Index supplied to `UGameplayStatics::GetPlayerPawn` to select the destination pawn. This is a player index, not a persistent player identifier. |

## Functions

### `UChasePlayer`

```cpp
UChasePlayer();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets the node's displayed name to `Chase Player`.

### `ExecuteTask`

```cpp
virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `OwnerComp` — Behavior Tree component that supplies the AI controller and player-pawn lookup context.
  * `NodeMemory` — Node memory passed to the base task.
* **Returns:** The base result if it is not `Succeeded`; otherwise `Failed` if the controller, its pawn, or selected player pawn is invalid, or if the move request fails. Returns `Succeeded` when the path-following request reports `AlreadyAtGoal`; otherwise, after registering for move completion, returns `InProgress`.
* **Behavior:** Calls the base implementation first. Then requests `MoveToActor` with acceptance radius `1.0`, stop-on-overlap disabled, pathfinding enabled, strafing enabled, no filter class, and partial paths allowed. If the request fails, returns `Failed`; if the path follower reports the player is already at the goal, returns `Succeeded`. For an accepted move, registers for `AIMessage_MoveFinished` using the controller's current move request ID and returns `InProgress`.

### `AbortTask`

```cpp
virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `OwnerComp` — Behavior Tree component supplying the AI controller.
  * `NodeMemory` — Unused node-memory argument.
* **Returns:** `Aborted`.
* **Behavior:** Stops movement if the Behavior Tree has a valid AI controller, then returns `Aborted` even if the controller is invalid.

## Lifecycle & Usage Notes

The node is created as part of a Behavior Tree and reads `PlayerId` at execution time. It requires an AI controller with a possessed pawn and an available player pawn at that index. An accepted move remains in progress while the node waits for the matching `AIMessage_MoveFinished`; aborting the task stops the controller's current movement. The task does not use a blackboard target or check perception/range conditions.

## Related

* [Movement & Targeting](limen-ai-system-movement-and-targeting.md)
* [Quick Start: Movement & Targeting](limen-ai-quickstart-movement-and-targeting.md)