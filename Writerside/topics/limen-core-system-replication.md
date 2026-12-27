# Replication Helpers

 | |
 :--- | :--- |
 **Module** | `LimenCore` |
 **Entry Point** | `ULimenReplicatedUObject`, `Limen::Replication` |
 **Dependencies** | `LimenCore`, `Core`, `CoreUObject`, `Engine`; `NetCore` when you use the fast array macro; `LevelSequence` is pulled in through `Utils/LimenUtils.h` |

## Overview & Problem Solved

A plain `UObject` has no network context: it has no net driver, no role and no owning connection, so it cannot send RPCs. This system provides three independent pieces:

* `ULimenReplicatedUObject` — a `UObject` base class that borrows the network context of an outer `AActor` so that subclasses can declare RPCs.
* `Limen::Replication` and the `NETWORK_PREDICTION` macro — header-only role checks that work on actors, actor components and `ULimenReplicatedUObject` instances.
* `DECLARE_STRUCT_OPS_TYPE_TRAITS` — a shorthand that enables the net delta serializer on a replicated struct (typically an `FFastArraySerializer`).

Use `ULimenReplicatedUObject` when a piece of replicated state or behavior does not justify an actor or component. If it needs its own relevancy, transform or ticking, use an actor or a replicated `UActorComponent` instead.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 `ULimenReplicatedUObject` | Reports itself as network-supported and routes RPCs through its outer actor. Exported with `LIMENCORE_API`. |
 `Limen::Replication` | Inline templates: `GetOwnerActor`, `IsAutonomousProxy`, `IsServerOrAutonomous`, `ShouldCallServerRPC`, `ShouldPerformNetworkPrediction`. |
 `NETWORK_PREDICTION` | Macro that runs an action locally on authority or autonomous proxy, and additionally calls a server RPC on the autonomous proxy. |
 `DECLARE_STRUCT_OPS_TYPE_TRAITS` | Macro in `Network/LimenNetworkUtils.h` that specializes `TStructOpsTypeTraits` with `WithNetDeltaSerializer`. |

`Network/LimenNetworkUtils.cpp` and `Utils/LimenReplicationUtils.cpp` contain no logic; everything in those two helpers lives in the headers.

### Proxy actor resolution

`GetNetworkProxyActor()` returns `GetTypedOuter<AActor>()`, cached in a `TWeakObjectPtr`. It walks the whole outer chain, so an object created with a component as its outer resolves to the component's actor. The cache is refreshed only when the cached actor becomes invalid.

### Helper semantics

 Function | Returns true when the owner actor |
 :--- | :--- |
 `IsAutonomousProxy` | exists and has `ROLE_AutonomousProxy` |
 `IsServerOrAutonomous` | has `ROLE_Authority` or `ROLE_AutonomousProxy` |
 `ShouldCallServerRPC` | exists and does not have `ROLE_Authority` (this includes simulated proxies) |
 `ShouldPerformNetworkPrediction` | exists and has `ROLE_AutonomousProxy` (same result as `IsAutonomousProxy`) |

`GetOwnerActor` returns the object itself for actors, `GetOwner()` for components and `GetNetworkProxyActor()` for `ULimenReplicatedUObject`. Any other type fails to compile through a `static_assert`. A null input yields `nullptr`, and every check then returns `false`.

## Lifecycle & Data Flow

1. **Initialization:** You create the object with `NewObject`, using the actor (or one of its components) as outer. The class itself registers nothing for replication. The server must replicate it as a subobject (`AddReplicatedSubObject` with `bReplicateUsingRegisteredSubObjectList`, or a `ReplicateSubobjects` override), and the reference should be held in a `UPROPERTY`.
2. **Runtime Execution:**
   * `GetFunctionCallspace` returns `Local` for static functions and functions without `FUNC_Net`. Otherwise it asks the proxy actor's `GetFunctionCallspace`; without a proxy actor it returns `Local`.
   * `CallRemoteFunction` returns `false` when the function, proxy actor or the actor's net driver is missing. Otherwise it calls `UNetDriver::ProcessRemoteFunction` with the proxy actor as the actor and `this` as the subobject, and returns `true`.
   * `NETWORK_PREDICTION(Action, RPC)` executes `Action` if `IsServerOrAutonomous(this)`; inside that branch it executes `RPC` if `IsAutonomousProxy(this)`. On a simulated proxy nothing happens.
3. **Teardown:** The object is ordinary garbage-collected memory. Remove it from the replicated subobject list (`RemoveReplicatedSubObject`) before dropping the last reference. The cached actor pointer is weak and does not keep the actor alive.

## Decoupling & Extension Points

* Subclass `ULimenReplicatedUObject`, declare `UFUNCTION(Server/Client/NetMulticast)` RPCs and override `GetLifetimeReplicatedProps` for replicated properties. The base class declares no replicated properties.
* `IsSupportedForNetworking`, `GetFunctionCallspace` and `CallRemoteFunction` are virtual and can be overridden.
* The role helpers have no dependency on a base class of yours; they only need one of the three supported types.
* `ALimenGameplayActor` uses `NETWORK_PREDICTION` for adding and removing itself from gameplay (see [Gameplay Framework](limen-core-system-gameplay-framework.md)).

## Limitations & Edge Cases

* **Replays:** `CallRemoteFunction` sends only through `ProxyActor->GetNetDriver()`. It does not iterate additional net drivers (for example the demo net driver), so RPCs sent from these objects are likely missing from replay recordings. <!-- TODO: verify replay behavior at runtime -->
* **Stale proxy after re-parenting:** if the object is renamed to a different outer while the old actor is still valid, the cached actor keeps being used.
* **No actor in the outer chain:** RPCs resolve as `Local`, so a server RPC silently runs on the caller.
* **Macro comment mismatch:** the header comment says `NETWORK_PREDICTION` "will always execute" the agnostic function. The code does not: simulated proxies (and actors with `ROLE_None`) execute nothing. The RPC condition is the autonomous proxy role, not the `NM_Client` net mode.
* **Macro hygiene:** `NETWORK_PREDICTION` expands to a bare `if` block, so a following `else` binds to it. Arguments containing unparenthesized commas (for example template argument lists) break it.
* **Prediction is one-way:** there is no rollback or reconciliation. If the server rejects the action, your replicated state has to correct the client.
* **`NetCore` is private:** `Network/LimenNetworkUtils.h` is a public header that includes `Net/Serialization/FastArraySerializer.h`, but `LimenCore` lists `NetCore` as a private dependency. Add `NetCore` to your own `Build.cs`.
* **Generic macro name:** `DECLARE_STRUCT_OPS_TYPE_TRAITS` has no `LIMEN_` prefix. It only sets `WithNetDeltaSerializer`; you still have to implement `NetDeltaSerialize`, and you cannot also specialize the traits separately for the same struct.
* **Threading:** nothing here is synchronized; use it from the game thread.

## Related

* [Quick Start: Replication Helpers](limen-core-quickstart-replication.md)
* [Module Overview](limen-core-module-overview.md)
