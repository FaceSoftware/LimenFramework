# Player Registry

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Entry Point** | `ALimenGameStateBase` |
 **Dependencies** | `Core`, `Engine`, `NetCore`, `LimenCore` (`Network/LimenNetworkUtils.h`) |

## Overview & Problem Solved

The engine's `AGameStateBase::PlayerArray` has no built-in change delegate for UI such as lobby rosters or scoreboards. The player registry keeps its own replicated list of player states and broadcasts `OnPlayerListChanged` on the server and on clients whenever that list changes.

The registry only contains what the Limen game mode (or your code) adds to it: players handled by `PostLogin` or seamless travel. It is not a mirror of `PlayerArray`, so bot player states created for AI controllers are not added. Use `PlayerArray` when you need every player state, and the registry when you need connected player controllers with change events.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenGameStateBase`](limen-game-framework-api-limen-game-state-base.md) | Holds the replicated registry, the local `PlayerList` cache and `OnPlayerListChanged`. |
 [`FReplicatedPlayerArray`](limen-game-framework-api-replicated-player-array.md) | `FFastArraySerializer` holding the entries. |
 [`FReplicatedPlayerArrayItem`](limen-game-framework-api-replicated-player-array-item.md) | Fast-array item holding a `TWeakObjectPtr` to an `APlayerState`. |
 `FPlayerListChanged` | Dynamic multicast delegate with a `const TArray<APlayerState*>& PlayersList` parameter. |
 [`ALimenGameModeBase`](limen-game-framework-api-limen-game-mode-base.md) | Server-side producer: adds and removes entries. |
 [`ALimenPlayerStateBase`](limen-game-framework-api-limen-player-state-base.md) | Default player state; adds `IsLocalPlayerState()`. |
 [`ALimenLobbyGameState`](limen-game-framework-api-limen-lobby-game-state.md) | Lobby specialization. It adds no members or behavior. |
 [`ALimenLobbyGameMode`](limen-game-framework-api-limen-lobby-game-mode.md) | Lobby specialization. Its `OnPostLogin` override only calls the parent. |

## Lifecycle & Data Flow

### Initialization

`GetLifetimeReplicatedProps` registers `ReplicatedPlayerList` with `COND_None`, `REPNOTIFY_Always` and push-model enabled.

`FReplicatedPlayerArray` declares its struct traits through `DECLARE_STRUCT_OPS_TYPE_TRAITS`, which is expected to enable `NetDeltaSerialize`.

<!-- TODO: verify DECLARE_STRUCT_OPS_TYPE_TRAITS (from LimenCore Network/LimenNetworkUtils.h) sets WithNetDeltaSerializer -->
<!-- TODO: verify replication with Iris or the push model enabled; the property is registered as push based but MARK_PROPERTY_DIRTY_FROM_NAME is never called, only fast array dirty marking -->

### Runtime Execution

**Server producers**

 Game Mode Event | Registry Call |
 :--- | :--- |
 `PostLogin` (after `Super`) | `AddPlayerToPlayerList(NewPlayer->PlayerState)` |
 `InitSeamlessTravelPlayer` (after `Super`, player controllers only) | `AddPlayerToPlayerList(PlayerState)` |
 `Logout` (before `Super`, player controllers only) | `RemovePlayerFromPlayerList(PlayerState)` |

**Add**

`AddPlayerToPlayerList` ignores invalid and already registered player states. Otherwise it appends an item, calls `MarkItemDirty`, then calls `PlayersListChanged()`.

**Remove**

`RemovePlayerFromPlayerList` finds the matching item. If none exists it returns without notifying. Otherwise it removes the item, calls `MarkArrayDirty`, then calls `PlayersListChanged()`.

**Notification**

`PlayersListChanged` rebuilds `PlayerList` from the items and broadcasts `OnPlayerListChanged`. On clients, `OnRep_LimenPlayerList` calls it when the replicated array arrives.

**Query**

`GetPlayerList()` (`BlueprintCallable`) returns a const reference to `PlayerList`.

`ALimenPlayerStateBase::IsLocalPlayerState()` returns `true` when the player state has a player controller and that controller is local.

### Teardown

Entries are removed on `Logout`. The items hold weak pointers, while the cached `PlayerList` is a `UPROPERTY` array rebuilt on each change. Delegate subscribers are responsible for unbinding.

## Decoupling & Extension Points

 Extension Point | Purpose |
 :--- | :--- |
 `OnPlayerListChanged` | `BlueprintAssignable`; lets UI observe membership without depending on the game mode. |
 `PlayersListChanged()` | Protected virtual, called on server and client after every change. Call `Super` so the cache is rebuilt. |
 `AddPlayerToPlayerList`, `RemovePlayerFromPlayerList` | Public C++ functions for custom producers such as bots. |
 `GameStateClass` | Swap in your own `ALimenGameStateBase` subclass. |

## Limitations & Edge Cases

* **No authority guard.** The add and remove functions do not check `HasAuthority()`. Call them on the server only; a client call changes only that client's local copy.
* **Null entries.** On clients an item can arrive before its player state resolves, or a player state can be destroyed without being removed. Always null-check list elements.
* **Ordering at login.** The player is added after `Super::PostLogin` returns. Engine hooks that run inside it, such as `OnPostLogin` and `HandleStartingNewPlayer`, do not yet see the new player in the registry.
* **Lobby classes are not paired.** `ALimenLobbyGameMode` inherits `GameStateClass = ALimenGameStateBase`. Assign `ALimenLobbyGameState` yourself if you want it.
* **Blueprint access is read-only.** Only `GetPlayerList` and the delegate are exposed.

## Related

* [Quick Start: Player Registry](limen-game-framework-quickstart-player-registry.md)
* [Gameplay Managers](limen-game-framework-system-gameplay-managers.md)
* [Module Overview](limen-game-framework-overview.md)
