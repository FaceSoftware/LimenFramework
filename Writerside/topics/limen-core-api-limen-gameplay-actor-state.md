# ELimenGameplayActorState

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Actors/LimenGameplayActor.h"` |
| **Inherits** | `uint8` enum class |
| **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

This enum is the replicated state vocabulary used by [`ALimenGameplayActor`](limen-core-api-limen-gameplay-actor.md). It distinguishes an actor that has not yet been initialized from active actors with collision on or off, and actors logically removed from gameplay. The actor applies visibility and collision state from this value both locally and when replication notifies clients.

## Values

| Value | Meaning |
| :--- | :--- |
| `Undefined` | Initial/default state; the state-change handler does not alter visibility or collision for this value. |
| `InGameplayCollisionEnabled` | Actor is visible and collision-enabled. |
| `InGameplayCollisionDisabled` | Actor is visible with collision disabled. |
| `OutOfGameplay` | Actor is hidden and collision-disabled, but remains an actor instance. |

## Lifecycle & Usage Notes

`ALimenGameplayActor` starts with `Undefined`. Use its add/remove methods rather than assigning the replicated state directly; those methods perform the local state application and server RPC routing.

## Related
* [Gameplay Actor API](limen-core-api-limen-gameplay-actor.md)
* [Gameplay Framework](limen-core-system-gameplay-framework.md)
* [Quick Start](limen-core-quickstart-gameplay-framework.md)