# UOpenDoor

| | |
| :--- | :--- |
| **Module** | `LimenAI` |
| **Header** | `#include "BTTasks/OpenDoor.h"` |
| **Inherits** | `UBTTaskNode` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

This Behavior Tree task reads a door actor from a blackboard object key and calls the door's `OpenDoor` method using the owning AI controller and pawn. It is typically placed after a node such as `UFindClosestDoor`, with optional movement or animation steps between them. The task does not move into interaction range or wait for the door to finish opening.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `DoorActor` | `FBlackboardKeySelector` | Engine-default selector; set in the Behavior Tree | `EditAnywhere, Category = "Blackboard"` | Blackboard object key containing the door to open. The constructor restricts the allowed key type to object values, but does not restrict it to `ALimenDoorBase`. |

## Functions

### `UOpenDoor`

```cpp
UOpenDoor();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets the node name to `Open Door` and adds `UBlackboardKeyType_Object` to the selector's allowed key types.

### `ExecuteTask`

```cpp
virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `OwnerComp` — Behavior Tree component providing the blackboard, AI controller, and world.
  * `NodeMemory` — Node memory passed to the base task.
* **Returns:** The base result if it is not `Succeeded`; otherwise returns `Failed` if the blackboard value is null, is not a valid same-world `ALimenDoorBase`, the controller has no valid pawn, or the door is already open. Returns `Succeeded` immediately after invoking `OpenDoor`.
* **Behavior:** Reads the selected object, casts it to `ALimenDoorBase`, validates the door and possessed pawn, then checks `IsOpen()`. For a valid closed door, calls `DoorPtr->OpenDoor(Controller, Pawn, false)` and returns success without checking the door's response.

## Lifecycle & Usage Notes

Configure `DoorActor` to an object key and ensure it contains a door in the Behavior Tree's world. A value of another object class passes the editor's object-key filter but fails the runtime cast. An already-open door is a task failure; a successful result means only that `OpenDoor` was called, not that the door has completed opening. This task performs no distance or reachability check.

## Related

* [Door Interaction](limen-ai-system-door-interaction.md)
* [Quick Start: Door Interaction](limen-ai-quickstart-door-interaction.md)
* [UFindClosestDoor](limen-ai-api-ufind-closest-door.md)