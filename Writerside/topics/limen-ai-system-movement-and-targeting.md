# Movement &amp; Targeting

| | |
| :--- | :--- |
| **Module** | `LimenAI` |
| **Entry Point** | Behavior Tree nodes: `UChasePlayer`, `UMoveAwayFromActor`, `UBTService_GetActorLocation`, `ULimenBTService_SetFocus` |
| **Dependencies** | `AIModule`, `Core` (public); `CoreUObject`, `Engine`, `NavigationSystem` (private) |

## Overview & Problem Solved

This system is a set of Behavior Tree nodes for common pursuit and retreat behavior: move toward a player, move away from a threat, keep a threat's location in the blackboard, and face a target at gameplay priority.

The nodes are independent. They share no state and communicate only through the blackboard and the AI controller, so you can combine them with engine nodes. Door handling is a separate system, [Door Interaction](limen-ai-system-door-interaction.md).

## Architecture & Key Components

| Type | Kind | Role |
| :--- | :--- | :--- |
| [`UChasePlayer`](limen-ai-api-uchase-player.md) | Task (`UBTTaskNode`) | Moves to a player pawn chosen by index and waits for the move to finish. |
| [`UMoveAwayFromActor`](limen-ai-api-umove-away-from-actor.md) | Task (`UBTTaskNode`) | Picks a navigable point away from a blackboard actor and requests a move to it. |
| [`UBTService_GetActorLocation`](limen-ai-api-ubtservice-get-actor-location.md) | Service (`UBTService`) | Writes a blackboard actor's location to a vector key. |
| [`ULimenBTService_SetFocus`](limen-ai-api-ulimen-btservice-set-focus.md) | Service (`UBTService_DefaultFocus`) | The engine's default-focus service at `Gameplay` priority, shown as **Set gameplay focus**. |

### Node Settings

| Node | Setting | Type | Default | Key filter |
| :--- | :--- | :--- | :--- | :--- |
| `UChasePlayer` | `PlayerId` | `uint32` | `0` | Not a blackboard key |
| `UMoveAwayFromActor` | `TargetActor` | Blackboard key | unset | None. Choose an object key that holds an actor. |
| `UMoveAwayFromActor` | `Radius` | `float` | `5000` | Not a blackboard key |
| `UBTService_GetActorLocation` | `Target` | Blackboard key | unset | Object keys, `AActor` |
| `UBTService_GetActorLocation` | `OutLocation` | Blackboard key | unset | Vector keys |
| `ULimenBTService_SetFocus` | Blackboard Key (inherited) | Blackboard key | Engine default | Inherited from the engine service |

## Lifecycle & Data Flow

### Initialization

There is nothing to register or boot. Unreal creates the nodes as part of a Behavior Tree asset. The tasks and services store no per-AI runtime state.

### Chase Player

1. Calls the base `ExecuteTask` and returns its result if it is not `Succeeded`.
2. Returns `Failed` if there is no AI controller or possessed pawn.
3. Gets the pawn with `UGameplayStatics::GetPlayerPawn(&OwnerComp, PlayerId)`. Returns `Failed` if there is none.
4. Calls `MoveToActor` on the player pawn with these arguments:

    | Argument | Value |
    | :--- | :--- |
    | Acceptance radius | `1.0` |
    | Stop on overlap | `false` |
    | Use pathfinding | `true` |
    | Can strafe | `true` |
    | Filter class | none |
    | Allow partial path | `true` |

5. Returns `Failed` if the request failed.
6. Returns `Succeeded` if the pawn is already at the goal.
7. Otherwise calls `WaitForMessage` for `UBrainComponent::AIMessage_MoveFinished` with the current move request ID, and returns `InProgress`.

The task has no tick. When the message arrives, the engine's default `UBTTaskNode` message handling finishes the task as `Succeeded` or `Failed`, according to the success flag of the message.

`AbortTask` calls `StopMovement()` on the AI controller, if it is valid, and returns `Aborted`.

### Move Away From Actor

1. Returns `Failed` without a controller, possessed pawn, or blackboard.
2. Reads the actor from `TargetActor`. Returns `Failed` if it is invalid or in another world.
3. Returns `Failed` if there is no navigation system or no default navigation data.
4. Computes the normalized direction from the target to the pawn. If both are at the same location, the direction is zero.
5. Sets a search center `Radius` units from the pawn in that direction.
6. Calls `GetRandomPointInNavigableRadius(center, Radius, ...)`. Returns `Failed` if no point is found. This is the *navigable* point query, not the *reachable* point query.
7. Calls `MoveToLocation(point)` with the engine's default arguments, so `Radius` does not affect the acceptance radius.
8. Returns `Failed` if the request failed, otherwise `Succeeded`. It does not wait for the movement to finish.

The search circle passes through the pawn's own position, so the chosen point can be very close to the pawn. `Radius` sets how far the retreat can reach, not a minimum distance.

The private `Actor` property is never read or written.

### Get Actor Location

On each service tick:

1. Calls the base `TickNode`.
2. Returns if there is no blackboard component or blackboard asset.
3. Copies both key selectors and resolves the copies against the asset.
4. Returns if the output key did not resolve.
5. Reads the target actor. If it is missing, not an actor, invalid, or in another world, **clears** the output key.
6. Otherwise writes `TargetActor->GetActorLocation()`.

The tick rate comes from the interval settings inherited from `UBTService`. `OnSearchStart` is overridden but only calls the base class, so the output is not refreshed there, although the header comment says keys are resolved at search start.

### Set Gameplay Focus

The class changes two things in its constructor: the node name, and `FocusPriority = EAIFocusPriority::Gameplay`. Everything else is the engine's `UBTService_DefaultFocus`: it sets the controller's focus from the selected blackboard actor or location while its branch is relevant, and releases it when the branch is left.

`Gameplay` is the highest engine focus priority, above `Move` and `Default`. The AI therefore keeps facing this target while path following moves it elsewhere.

### Teardown

There are no handles, delegates, or timers to release in the module's own code. The engine stops the chase task's message observation when the task ends, and the inherited focus service handles its own focus cleanup.

## Decoupling & Extension Points

* All four classes are exported (`LIMENAI_API`) and can be subclassed.
* `ExecuteTask` is virtual on both tasks, `AbortTask` is also overridden on the chase task, and `TickNode` and `OnSearchStart` are virtual on the location service.
* The blackboard is the only contract between these nodes and the rest of your AI.
* No node declares a `BlueprintNativeEvent`, delegate, or Gameplay Tag.

## Limitations & Edge Cases

* `PlayerId` is an index into the world's player controllers, not a stable player identifier. The chase task does not pick the nearest player.
* `Chase Player` checks no range, sight, or perception. Gate it with decorators.
* `Chase Player` asks for an acceptance radius of `1.0` with stop-on-overlap disabled. Check that the move can complete when the two collision capsules touch.
<!-- TODO: verify at runtime whether Chase Player's move completes when the pawns collide -->
* Aborting `Chase Player` calls `StopMovement()`, which stops the controller's current movement.
* `Move Away From Actor` uses the full 3D direction, so a height difference tilts the search center up or down.
* The search point is random. Running the task repeatedly, for example in a tight loop, keeps issuing different destinations.
* Both tasks need a pawn that can follow paths. The retreat task also needs navigation data in the level.
* Set both keys of the location service explicitly. An empty selector can be resolved by the engine to another compatible key.
* Behavior Trees run where the AI controller exists, normally the server. These nodes add no replication.
* Apart from the focus service, the class names have no `Limen` prefix, so they can collide with similarly named project classes.

## Related

* [Quick Start: Movement &amp; Targeting](limen-ai-quickstart-movement-and-targeting.md)
* [`UChasePlayer` API Reference](limen-ai-api-uchase-player.md)
* [Module Overview](limen-ai-overview.md)
