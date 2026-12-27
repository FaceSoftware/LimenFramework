# ALimenGameStateBase

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Header** | `#include "GameState/LimenGameStateBase.h"` |
 **Inherits** | `AGameStateBase` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenGameStateBase` maintains a replicated registry of player states and exposes a local `TArray<APlayerState*>` plus a dynamic multicast notification for membership changes. Its authoritative membership is a `FReplicatedPlayerArray` fast array; clients rebuild their local view through the replication notification, while the game mode adds and removes players during login, logout, and seamless travel. Use its methods and event rather than maintaining a second connection list when gameplay needs the current players.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnPlayerListChanged` | `FPlayerListChanged` | No listeners | `BlueprintAssignable` | Dynamic multicast delegate broadcast with the refreshed player list whenever local registry membership is rebuilt. |
| `ReplicatedPlayerList` | `FReplicatedPlayerArray` | Empty | `UPROPERTY(ReplicatedUsing="OnRep_LimenPlayerList")`, private | Fast-array registry replicated with `COND_None`, `REPNOTIFY_Always`, and push-model replication parameters. |
| `PlayerList` | `TArray<APlayerState*>` | Empty | `UPROPERTY()`, private | Local accessible view rebuilt from the weak player-state pointers in `ReplicatedPlayerList.Items`. |

`FPlayerListChanged` is declared as a dynamic multicast delegate with a `const TArray<APlayerState*>&` parameter.

## Functions

### `GetLifetimeReplicatedProps`

```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** C++ override.
* **Parameters:** `OutLifetimeProps` — Unreal's lifetime-property output list.
* **Returns:** None.
* **Behavior:** Calls the superclass and registers `ReplicatedPlayerList` using `DOREPLIFETIME_WITH_PARAMS_FAST` with no condition, always-notify behavior, and push-model enabled.

### `AddPlayerToPlayerList`

```cpp
void AddPlayerToPlayerList(APlayerState* NewPlayer);
```
* **Specifiers:** C++ only.
* **Parameters:** `NewPlayer` — player state to add; invalid and null objects are ignored.
* **Returns:** None.
* **Behavior:** Rejects invalid player states and duplicates (equality is player-state identity). Otherwise appends a fast-array item, marks that item dirty for replication, rebuilds `PlayerList`, and broadcasts `OnPlayerListChanged`.

### `RemovePlayerFromPlayerList`

```cpp
void RemovePlayerFromPlayerList(APlayerState* Player);
```
* **Specifiers:** C++ only.
* **Parameters:** `Player` — player state to remove.
* **Returns:** None.
* **Behavior:** Finds the first item whose weak player-state pointer equals `Player`. If found, removes it, marks the array dirty, rebuilds the local list, and broadcasts. If absent, it does nothing and does not broadcast.

### `GetPlayerList`

```cpp
UFUNCTION(BlueprintCallable)
const TArray<APlayerState*>& GetPlayerList() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Const reference to the current local `PlayerList` array.
* **Behavior:** Returns the cached array directly; it is refreshed by membership mutation on the server and by the replication notification on clients.

### `PlayersListChanged`

```cpp
virtual void PlayersListChanged();
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Clears/reserves the local list, appends the resolved `Get()` pointer from every fast-array item (including null results for expired weak references), then broadcasts the resulting list.

### `OnRep_LimenPlayerList`

```cpp
UFUNCTION()
virtual void OnRep_LimenPlayerList();
```
* **Specifiers:** `UFUNCTION`, private, virtual.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Invokes `PlayersListChanged` after the replicated fast array is notified, refreshing the local array and broadcasting the event.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnPlayerListChanged` (`FPlayerListChanged`) | `void(const TArray<APlayerState*>& PlayersList)` | After `PlayersListChanged` rebuilds the local array, on a successful add/remove or on the replication notification. Duplicate/invalid adds and unsuccessful removals do not broadcast. |

## Lifecycle & Usage Notes

`ALimenGameModeBase` maintains server-side membership at login/logout and seamless-travel entry. Add/remove operations mark the fast array appropriately and immediately update the server's view; replicated updates invoke `OnRep_LimenPlayerList` on receiving instances. `PlayerList` is an ordinary local view rather than the replication payload, and its returned reference should not be retained across membership changes. The entries themselves hold weak pointers, so expired player states can resolve to null in the rebuilt list.

```cpp
const TArray<APlayerState*>& Players = GameState->GetPlayerList();
```

## Related
* [Player Registry System](limen-game-framework-system-player-registry.md)
* [Quick Start: Player Registry](limen-game-framework-quickstart-player-registry.md)
* [`FReplicatedPlayerArray` API](limen-game-framework-api-replicated-player-array.md)
* [Module Overview](limen-game-framework-overview.md)