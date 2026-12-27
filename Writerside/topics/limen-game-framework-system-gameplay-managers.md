# Gameplay Managers

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Entry Point** | `ALimenGameModeBase` |
 **Dependencies** | `Core`, `Engine`, `LimenCore` (`ALimenGameplayManager`), `GameplayTags` |

## Overview & Problem Solved

Match-wide rules (scoring, objectives, spawn control and so on) often end up piled into one large game mode. This system lets each concern live in its own `ALimenGameplayManager` actor. `ALimenGameModeBase` finds the managers placed in the level, spawns the configured ones, binds each to itself, and offers typed lookup, bulk reset and tagged actor registration.

The same class also:

* broadcasts pause state changes through `OnGamePauseStateChanged`;
* exposes a per-player tick hook, `TickPlayerState`;
* optionally flushes level streaming during initialization;
* sets the Limen default gameplay classes and `bUseSeamlessTravel = true`.

Use a gameplay manager for server-authoritative logic that needs a presence in the world. A game mode exists only on the server, so managers reached through it cannot be looked up from clients.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenGameModeBase`](limen-game-framework-api-limen-game-mode-base.md) | Owns the manager registry, pause notifications and the player-state tick. |
 [`ALimenGameplayManager`](limen-core-api-limen-gameplay-manager.md) | Manager base class from `LimenCore`. The game mode calls `BindGameMode`, `NotifyActorRegistry` and `Reset` on it. |
 `ManagersClassList` | `TSet` of soft classes (`EditDefaultsOnly`) spawned during `InitGame`. |
 `ManagersList` | Private `TMap` from manager class to weak instance pointer. |
 `FGamePauseDelegate` | Dynamic multicast delegate with a `bool bIsPaused` parameter. |
 `FGameplayTag` | Identifier passed along with an actor when it is registered with managers. |

## Lifecycle & Data Flow

### Initialization

`InitGame` runs `Super::InitGame` and then, in this order:

1. `SetupManuallyPlacedManagers()` iterates every `ALimenGameplayManager` in the world, calls `BindGameMode(this)` and records it under its class.
2. `SpawnManagers()` walks `ManagersClassList`. For each entry it rejects a null soft pointer, calls `LoadSynchronous()`, spawns the actor, then binds and records it. Each failure raises an `ensureAlways` and skips that entry.
3. If `bFullyFlushLevelStreamingAtStart` is `true` (the default), `GetWorld()->FlushLevelStreaming()` runs, followed by the `InitialLevelStreamingComplete()` hook. The hook runs before actors receive `BeginPlay`. It is not called when the flag is `false`.

`InitGame` runs before the game mode has spawned the game state. Do not call `GetLimenGameState()` from a manager's binding logic or from `InitialLevelStreamingComplete()`, because it asserts when no game state exists.

`ALimenGameModeBase::BeginPlay` only calls the parent implementation.

### Runtime Execution

**Lookup**

 Function | Behavior |
 :--- | :--- |
 `GetManager<T>()` | Returns the first tracked manager that casts to `T`, or `nullptr`. |
 `GetManager<T>(ManagerClass)` | Returns the first tracked manager for which `IsA(ManagerClass)` is true, cast to `T`. The result is `nullptr` if that cast fails, and no further managers are tried. |
 `GetManagers<T>()` | Returns every tracked, still valid manager that casts to `T`. |

The order of results follows map iteration and should not be treated as a priority.

**Registration and reset**

* `RegisterActorWithManager(Actor, Id)` calls `NotifyActorRegistry(Id, Actor)` on every tracked manager.
* `RegisterActorWithManager<ManagerClass>(Actor, Id)` does the same for managers of that type only.
* `ResetManagers()` calls `Reset()` on every tracked manager. Nothing in this module calls `ResetManagers()` automatically.

Lookup, registration and reset all skip managers that have been destroyed.

**Pause**

`SetPause` and `ClearPause` call the parent implementation and broadcast `OnGamePauseStateChanged` (`true` or `false`) only when it returns `true`.

**Tick**

`Tick` calls `TickGameState(GameState, DeltaSeconds)` when a game state exists. The default `TickGameState` loops over `PlayerArray` and calls `TickPlayerState` for each entry. `TickPlayerState` is empty. The constructor sets `bTickEvenWhenPaused = true`, so these hooks are intended to run during pause.

The constructor does not set `PrimaryActorTick.bCanEverTick`. Set it to `true` in your subclass if you rely on `TickPlayerState`.

<!-- TODO: verify whether AGameModeBase enables PrimaryActorTick.bCanEverTick by default in the target engine version; if not, Tick, TickGameState and TickPlayerState never run without a subclass enabling it -->

**Player state tracking**

`PostLogin`, `Logout` and `InitSeamlessTravelPlayer` feed the [Player Registry](limen-game-framework-system-player-registry.md).

### Teardown

The game mode holds managers through weak pointers only; the world owns the actors. The module contains no manager-specific teardown, and entries are never removed from `ManagersList`. Entries for destroyed managers stay in the map and are skipped.

## Decoupling & Extension Points

 Extension Point | Purpose |
 :--- | :--- |
 `ManagersClassList` | Add or swap managers per game mode subclass without code coupling. |
 Level-placed managers | Add a manager to one map only. |
 `InitialLevelStreamingComplete()` | Virtual hook for setup after the initial streaming flush, before actors `BeginPlay`. The base implementation is empty. |
 `TickGameState`, `TickPlayerState` | Virtual per-frame hooks. |
 `OnGamePauseStateChanged` | `BlueprintAssignable` notification for pause-aware systems. |

## Limitations & Edge Cases

* **One tracked instance per class.** `ManagersList` is keyed by class. If two managers share a class (two placed actors, or one placed and one spawned), both are bound, but only the last one recorded is visible to lookup, reset and registration.
* **Destroyed managers are not replaced.** A destroyed manager is skipped, but nothing respawns it. Its map entry remains.
* **Streamed sublevels.** Placed managers are collected *before* the streaming flush, so managers in sublevels not yet loaded at that moment are not bound.
* **Late spawns.** Managers spawned after `InitGame` are not registered. There is no public registration function for managers.
* **Game state type.** `GetLimenGameState()` uses `check`. If `GameStateClass` is not an `ALimenGameStateBase`, `PostLogin` asserts.
* **Repeated pause calls.** Each successful `SetPause` or `ClearPause` broadcasts, even if the paused state did not actually change.
* **Server only.** Game modes, and therefore this registry, do not exist on clients.
* **Default HUD cannot spawn.** The constructor sets `HUDClass` to `ALimenBaseHUD`, which is declared `Abstract`. Set `HUDClass` to a concrete subclass.

<!-- BUG: ALimenGameModeBase sets HUDClass to ALimenBaseHUD, which is declared Abstract and cannot be spawned -->

## Related

* [Quick Start: Gameplay Managers](limen-game-framework-quickstart-gameplay-managers.md)
* [Module Overview](limen-game-framework-overview.md)
