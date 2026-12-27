# UMoveAwayFromActor

| | |
| :--- | :--- |
| **Module** | `LimenAI` |
| **Header** | `#include "BTTasks/MoveAwayFromActor.h"` |
| **Inherits** | `UBTTaskNode` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

This Behavior Tree task uses a blackboard actor as a threat and asks the AI controller to move toward a randomly selected navigable point away from that actor. It is a one-shot request: it returns a task result as soon as the path-following request is accepted or rejected. It does not wait for the pawn to reach its destination.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `TargetActor` | `FBlackboardKeySelector` | Engine-default selector; set in the Behavior Tree | `EditAnywhere` | Blackboard object key containing the actor to move away from. No key filter is added in this class. |
| `Actor` | `TObjectPtr<AActor>` | `nullptr` after UObject initialization | `UPROPERTY()` | Private cached actor pointer. The current implementation neither reads nor writes this member. |
| `Radius` | `float` | `5000` (set by the constructor) | `EditAnywhere` | Distance used to offset the navigation query center away from the target and radius passed to `GetRandomPointInNavigableRadius`. It is not passed as the `MoveToLocation` acceptance radius. |

## Functions

### `UMoveAwayFromActor`

```cpp
UMoveAwayFromActor();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets `Radius` to `5000`.

### `ExecuteTask`

```cpp
virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `OwnerComp` — Behavior Tree component supplying the controller, blackboard, and world.
  * `NodeMemory` — Unused node-memory argument.
* **Returns:** `Failed` when the controller pawn, blackboard, same-world target, navigation system, default navigation data, navigable-point query, or move request is unavailable/invalid. Returns `Succeeded` when the move request does not fail; this does not mean movement has finished.
* **Behavior:** Computes the normalized 3D direction from the target to the pawn, offsets the pawn's location by `Radius` along that direction, and requests a random navigable point within `Radius` of that center. It calls `MoveToLocation` with the selected point as its only explicit argument, so the movement request uses the engine's default values for the other parameters. A failed movement request returns `Failed`; any other request result returns `Succeeded` without waiting for arrival.

## Lifecycle & Usage Notes

Set `TargetActor` to an object key containing a valid actor in the same world. The level must have a navigation system and default navigation data. If target and pawn locations coincide, the normalized direction is zero and the search center remains at the pawn. The random point query is navigability-based, not a reachability query.

The task's `Radius` controls the offset and random-point query only; `MoveToLocation` receives no explicit acceptance radius. If the pawn and target are at the same location, the normalized direction is zero and the query center remains at the pawn's location. The task reports success when the path-following request is accepted, not when the pawn reaches the destination.

## Related

* [Movement & Targeting](limen-ai-system-movement-and-targeting.md)
* [Quick Start: Movement & Targeting](limen-ai-quickstart-movement-and-targeting.md)