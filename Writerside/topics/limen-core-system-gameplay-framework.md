# Gameplay Framework

 | |
 :--- | :--- |
 **Module** | `LimenCore` |
 **Entry Point** | `ALimenGameplayManager` (logic), `ALimenGameplayActor` (world objects) |
 **Dependencies** | `LimenCore`, `Core`, `CoreUObject`, `Engine`, `GameplayTags` |

## Overview & Problem Solved

The gameplay framework provides two independent abstract base actors:

* `ALimenGameplayActor` is a replicated actor that can be logically removed from the game and brought back without being destroyed. Removal hides it and disables its collision. Use it for pickups, doors, hazards, or pooled objects whose instance must survive. If the object never needs to return, call `Destroy()` instead.
* `ALimenGameplayManager` is an `AInfo` that owns game-wide logic and receives actors through Gameplay Tag keyed callbacks. It avoids hard references from level actors to manager logic. Use it for level or mode specific rules. For logic that needs no placement or Blueprint subclass, an engine subsystem may be simpler.

The two classes do not reference each other. A gameplay actor does not register itself with any manager.

## Architecture & Key Components

`ALimenGameplayActor` holds one replicated state value. A virtual hook, `GameplayStateChanged()`, translates that value into visibility and collision. The public API predicts the change locally on an autonomous proxy and forwards it to the server with a reliable RPC.

`ALimenGameplayManager` holds a `TMap<FGameplayTag, TFunction<void(AActor*)>>`. Derived classes fill it in `RegisterActors()`. External code delivers actors with `NotifyActorRegistry()`. The manager also holds a weak pointer to a game mode supplied through `BindGameMode()`.

 Type | Role |
 :--- | :--- |
 `ALimenGameplayActor` | Abstract, Blueprintable, replicated actor with an in/out-of-gameplay state. |
 `ELimenGameplayActorState` | `Undefined`, `InGameplayCollisionEnabled`, `InGameplayCollisionDisabled`, `OutOfGameplay`. |
 `ALimenGameplayManager` | Abstract, Blueprintable manager with tag-based actor registration. |

## Lifecycle & Data Flow

1. **Initialization:**
    * The actor constructor enables ticking and replication, sets `bAlwaysRelevant = true`, and sets the state to `Undefined`. Nothing changes the state in `BeginPlay`.
    * The manager constructor enables ticking, including while paused.
    * The manager boots in `PostInitializeComponents()`. If `CanStart()` succeeds it runs `RegisterActors()`, then `Start()`, then `BP_Start()`, and only then sets the initialized flag.
    * `CanStart()` requires a game world and exactly one actor matching `GetClass()`, subclasses included. On failure in a game world it logs an error and destroys itself on the next tick.
2. **Runtime Execution:**
    * `RemoveFromGameplay()` and `AddToGameplay()` act only when the local role is `ROLE_Authority` or `ROLE_AutonomousProxy`. An autonomous proxy applies the change locally and also calls the server RPC.
    * The internal functions ignore a request for the current state. Otherwise they set the value, mark it dirty (push model), and call `GameplayStateChanged()`.
    * Other clients receive the value through `OnRep_GameplayState()`, which calls `GameplayStateChanged()`. The notify condition is `REPNOTIFY_OnChanged`.
    * `GameplayStateChanged()` maps the states as follows. `InGameplayCollisionEnabled`: visible, collision on. `InGameplayCollisionDisabled`: visible, collision off. `OutOfGameplay`: hidden, collision off. `Undefined`: nothing.
    * `NotifyActorRegistry(Id, Actor)` looks up `Id` by exact tag match and runs the callback synchronously. Unknown tags are ignored silently.
3. **Teardown:** Neither class overrides `EndPlay`. The registration map is released with the manager. The game mode is held weakly.

## Decoupling & Extension Points

* `ALimenGameplayActor::GameplayStateChanged()` is a protected virtual for C++ subclasses. It is not a `UFUNCTION`, so there is no Blueprint event for state changes.
* `ALimenGameplayManager::RegisterActors()`, `Start()`, and `CanStart()` are protected virtuals. `NotifyActorRegistry()` is a public virtual.
* `BP_Start` (shown as **On Manager Initialized**) is the Blueprint hook.
* `AddOrReplaceRegistration` has overloads for an `AActor*` callback, a typed `TFunction`, a `TWeakObjectPtr` output pointer, and a member function. In the member function overload the actor type cannot be deduced, so pass it explicitly: `AddOrReplaceRegistration<AMyDoor>(Tag, this, &AMyManager::HandleDoor)`.
* Gameplay Tags are the only contract between a registering actor and the manager.

## Limitations & Edge Cases

* **Most clients cannot change actor state.** A level or server-spawned actor is normally a simulated proxy on clients, so both public calls do nothing there, silently. Route client requests through an owned object such as the player controller.
* **RPC ownership.** The server RPCs also need an owning connection. An autonomous proxy without one would predict a change that the server never receives.
* **State starts as `Undefined`.** `IsRemovedFromGameplay()` returns `false`, and the actor keeps whatever visibility and collision it was authored with.
* `bAlwaysRelevant = true` replicates every instance to every connection. Consider the cost for large counts.
* **No replay of registrations.** An actor that notifies before the manager has run `RegisterActors()` is lost.
* **Game mode is null during startup.** `Start()` and `BP_Start` run inside `PostInitializeComponents()`. `GetGameMode()` returns `nullptr` there unless `BindGameMode()` was called during a deferred spawn, before `FinishSpawning`. The header comment saying `Start()` runs at game mode `BeginPlay` is inaccurate.
* Nothing in `LimenCore` calls `BindGameMode()` or `NotifyActorRegistry()`. Your code must call them.
* `HasInitialized()` returns `false` while `Start()` and `BP_Start` are running.
* **Duplicate level-placed managers of one class all fail** `CanStart()` and are all destroyed. A base-class manager also counts subclass instances.
* `GetGameplayManager()` returns the first match found by an actor iterator, including subclasses. It does not require the manager to be initialized. It asserts if the world context cannot be resolved. <!-- TODO: verify behavior when ManagerClass is None from Blueprint -->
* The managers are not replicated by this class (`AInfo` default). Server and clients do not share manager state.
* `AddOrReplaceRegistration` callbacks capture raw pointers (`Object`, `OutPtr`). These are not garbage-collection safe, so the targets must outlive the manager.
* `BindGameMode`, `NotifyActorRegistry`, and `HasInitialized` are C++ only.
* The public header uses `FGameplayTag`. Add `GameplayTags` to your own `Build.cs`.

## Related

* [Quick Start: Gameplay Framework](limen-core-quickstart-gameplay-framework.md)
* [Module Overview](limen-core-module-overview.md)
