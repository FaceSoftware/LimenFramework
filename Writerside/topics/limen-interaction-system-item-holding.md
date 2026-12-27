# Item Holding

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Entry Point** | `ULimenHoldComponent` |
 **Dependencies** | `LimenCore` (`NETWORK_PREDICTION`, public); `CoreUObject`, `Engine`, `NetCore` (private) |

## Overview & Problem Solved

This system tracks which single actor a character is currently holding and tells every machine when that changes. It is a replicated reference with notifications: it does not attach, move, hide or enable anything. Your code reacts to the change delegate to do that.

For carrying physics objects in front of the camera, see the physics detector in [Interaction Detection](limen-interaction-system-interaction-detection.md). For named equipment slots, see [Slot Inventory](limen-interaction-system-slot-inventory.md).

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenHoldComponent`](limen-interaction-api-ulimen-hold-component.md) | Stores the held actor, routes requests to the server and broadcasts changes. |
 [`FLimenItemHoldComponent_ReplicatedData`](limen-interaction-api-flimen-item-hold-component-replicated-data.md) | Replicated `Current` and `Previous` actor pair. |
 [`ILimenHoldableItem`](limen-interaction-api-ilimen-holdable-item.md) | Empty marker interface for holdable actors. The component does not check it. |

### API

Member | Blueprint | Behaviour |
:--- | :--- | :--- |
`Hold(Actor)` | Callable | Holds the actor, replacing any current one. Null is ignored. |
`StopHolding()` | Callable | Clears the held actor. |
`IsHoldingSomething()` | Callable | `true` when an actor is held. |
`IsHoldingSomething<T>()` | C++ | `true` when the held actor is a `T`. |
`GetActor()` | Callable | Held actor or null. |
`GetActor<T>()` / `GetActorChecked<T>()` | C++ | Cast, or checked cast that asserts on failure. `T` must derive from `AActor`. |
`GetInterface<I>()` | C++ | Held actor wrapped in `TScriptInterface<I>`; `I` is the `I`-prefixed interface class. Check the result before use. |
`OnItemChanged` | C++ | Public native multicast delegate `(AActor* Old, AActor* New)`. |

## Lifecycle & Data Flow

### Initialization

The constructor calls `SetIsReplicatedByDefault(true)`. The replicated data (`WeaponData`) is push-based, sent to all connections (`COND_None`) and notifies on change. Nothing is held initially, and the component does not tick or bind anything.

### Runtime Execution

1. `Hold` returns immediately for a null actor. `Hold` and `StopHolding` then dispatch through `NETWORK_PREDICTION`, with a local path (`Agnostic_Hold` / `Agnostic_StopHolding`) and the reliable `Server_Hold` / `Server_StopHolding` RPCs. The server RPCs run the same local path.
   <!-- TODO: verify NETWORK_PREDICTION semantics (LimenCore, Utils/LimenReplicationUtils.h), including whether clients apply the change locally first and what happens to a predicted change the server never applies. -->
2. Applying a hold: if the actor is null or already held, nothing changes and no notification is sent (the authority still marks the property dirty). Otherwise `Previous = Current`, `Current = Actor`, the property is marked dirty on the authority and `OnItemChanged(Previous, Current)` is broadcast.
3. Applying a stop: `Previous = Current`, `Current = nullptr`, the property is marked dirty on the authority and `OnItemChanged(Previous, Current)` is broadcast, even when nothing was held.
4. Clients run `OnRep_WeaponData`. If the received `Current` differs from the client's earlier value, `OnItemChanged(OldCurrent, Current)` is broadcast, where `OldCurrent` is the actor the client had before this update. A change to `Previous` alone is not reported.

### Teardown

There is no teardown logic: destroying the component, its owner or the held actor sends no notification.

## Decoupling & Extension Points

* Bind `OnItemChanged` to drive attachment, animation or input.
* Implement `ILimenHoldableItem` to mark eligible actors and check it in your own code before calling `Hold`.

The class has no virtual hooks for holding.

## Limitations & Edge Cases

* **Clients can skip intermediate actors.** If several server changes are combined into one update, the client gets a single notification from the actor it had to the latest one. `Old` is still the actor the client had, so releasing `Old` is correct.
* **Late binding.** A value that replicated before you bound `OnItemChanged` is not broadcast again. Read `GetActor()` after binding.
* The server performs no validation of range or eligibility.
* The server RPCs only work when the component's owner is owned by the calling client's connection.
* `ILimenHoldableItem`'s UInterface wrapper is declared without `LIMENINTERACTION_API`.
  <!-- TODO: verify that ImplementsInterface(ULimenHoldableItem::StaticClass()) links from other modules. -->

## Related

* [Quick Start: Item Holding](limen-interaction-quickstart-item-holding.md)
* [Module Overview](limen-interaction-module-overview.md)
