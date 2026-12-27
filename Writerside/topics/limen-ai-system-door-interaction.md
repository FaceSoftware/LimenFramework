# Door Interaction

| | |
| :--- | :--- |
| **Module** | `LimenAI` |
| **Entry Point** | Behavior Tree tasks `UFindClosestDoor` and `UOpenDoor` |
| **Dependencies** | `AIModule`, `Core` (public); `CoreUObject`, `Engine`, `LimenCore`, `LimenDoors`, `LimenInteraction` (private) |

<!-- TODO: module ownership of ALimenDoorBase, ULimenMath and the interaction components is taken from the documentation tree and was not verified against those modules' sources -->

## Overview & Problem Solved

This system lets an AI use the game's doors from a Behavior Tree. One task picks the closest door among the actors the pawn can currently interact with and stores it in the blackboard. A second task opens the door stored there.

Splitting the work in two lets you put your own steps between them, such as moving to the door or playing an animation. The blackboard object key is the only link between the tasks, so each one also works with another producer or consumer of that key.

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`UFindClosestDoor`](limen-ai-api-ufind-closest-door.md) | Task. Searches the pawn's in-range interactables and writes the closest door to `DoorActor`. |
| [`UOpenDoor`](limen-ai-api-uopen-door.md) | Task, shown as **Open Door**. Opens the door in `DoorActor` if it is closed. |
| [`ULimenProximityInteractionComponent`](limen-interaction-api-ulimen-proximity-interaction-component.md) | External, from `LimenInteraction`. Must be on the AI pawn. Supplies the set of interactable actors in range. |
| [`ULimenMath`](limen-core-api-limen-math.md) | External, from `LimenCore`. `GetClosestActorOfClassTo` chooses the closest candidate of the door class. |
| [`ALimenDoorBase`](limen-doors-api-alimen-door-base.md) | External, from `LimenDoors`. The door type, queried with `IsOpen()` and opened with `OpenDoor(...)`. |

### Node Settings

| Node | Setting | Type | Key filter |
| :--- | :--- | :--- | :--- |
| `UFindClosestDoor` | `DoorActor` | Blackboard key, category `Blackboard` | None |
| `UOpenDoor` | `DoorActor` | Blackboard key, category `Blackboard` | Object keys. Not limited to the door class. |

## Lifecycle & Data Flow

### Initialization

There is nothing to register. The search range and the list of interactables belong to the interaction component, not to `LimenAI`.

### Find Closest Door

1. Calls the base `ExecuteTask` and returns its result if it is not `Succeeded`.
2. Returns `Failed` without a blackboard component.
3. Returns `Failed` without an AI controller or possessed pawn.
4. Gets the pawn's first component of class `ULimenInteractionComponent`, then casts it to `ULimenProximityInteractionComponent`. Returns `Failed` if either step yields nothing.
5. Copies `GetAllInteractableActorsInRange()` into an array.
6. Removes invalid actors and actors from another world.
7. Calls `ULimenMath::GetClosestActorOfClassTo(PawnLocation, Candidates, ALimenDoorBase::StaticClass())` and casts the result.
8. Writes the result to `DoorActor`, **including `nullptr`** when no door was found.
9. Returns `Succeeded` if a door was found, otherwise `Failed`.

The failures in steps 1–4 happen before the write, so the key keeps its previous value.

The task does not check whether the door is open, locked, or reachable.

### Open Door

1. Calls the base `ExecuteTask` and returns its result if it is not `Succeeded`.
2. Returns `Failed` without a blackboard component.
3. Returns `Failed` if `DoorActor` holds nothing.
4. Returns `Failed` unless the value is a valid `ALimenDoorBase` in the same world and the controller has a pawn.
5. Returns `Failed` if `DoorPtr->IsOpen()`.
6. Calls `DoorPtr->OpenDoor(Controller, Pawn, false)`.
7. Returns `Succeeded` immediately.

The task does not check the door's response and does not wait for the door to finish moving. `Succeeded` means the open call was made, not that the door is now open. It applies no distance check of its own.

<!-- TODO: verify the meaning of the third OpenDoor argument (false) and how ALimenDoorBase handles locked doors -->

### Teardown

Both tasks finish within `ExecuteTask`. They keep no state, timers, or delegate bindings. The blackboard entry stays until another write clears it.

## Decoupling & Extension Points

* `ExecuteTask` is a public virtual override on both tasks, and both classes are exported (`LIMENAI_API`), so you can subclass them.
* To choose doors differently, replace `Find Closest Door` with your own task that writes the same object key.
* To change which actors are candidates, configure or subclass the interaction component.
* Door behavior itself stays in `ALimenDoorBase` and its subclasses.
* The tasks declare no delegates, Blueprint events, or Gameplay Tags.

## Limitations & Edge Cases

* If the pawn has several interaction components, only the first one of the base class is checked. If that one is not a proximity component, the search fails even when another one is.
* The closest door can already be open. `Open Door` then fails, and the next search can pick the same door again.
* An open door is reported as a failure by `Open Door`, so a sequence stops there. Wrap it in a decorator or selector if an open door should let the AI continue.
* "Closest" depends on `ULimenMath`, which is given locations only. It does not consider path length or walls.
* The tasks do not move the pawn. Add a move step if the AI must walk up to the door.
* Both tasks run where the Behavior Tree runs, normally the server. Replication of the door state is up to the door class.

## Related

* [Quick Start: Door Interaction](limen-ai-quickstart-door-interaction.md)
* [`UFindClosestDoor` API Reference](limen-ai-api-ufind-closest-door.md)
* [Module Overview](limen-ai-overview.md)
