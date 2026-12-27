# ALimenLobbyGameState

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Header** | `#include "GameState/LimenLobbyGameState.h"` |
 **Inherits** | `ALimenGameStateBase` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenLobbyGameState` is a lobby-specific game-state class. It currently adds no fields or behavior; it inherits the replicated player registry, `GetPlayerList`, and `OnPlayerListChanged` from `ALimenGameStateBase`. Select it when a lobby needs a distinct game-state class for project configuration or future extension while retaining the base registry behavior.

## Properties

This class declares no properties of its own. It inherits the registry and change delegate documented for [`ALimenGameStateBase`](limen-game-framework-api-limen-game-state-base.md).

## Functions

This class declares no functions of its own; its implementation file contains only the header include. All registry behavior is inherited from `ALimenGameStateBase`.

## Lifecycle & Usage Notes

The lobby game state follows the parent class's replication and membership lifecycle. The base game mode selects `ALimenGameStateBase` by default, not this lobby specialization; configure `GameStateClass` on the lobby's game mode if this subclass is required.

## Related
* [Player Registry System](limen-game-framework-system-player-registry.md)
* [Quick Start: Player Registry](limen-game-framework-quickstart-player-registry.md)
* [`ALimenGameStateBase` API](limen-game-framework-api-limen-game-state-base.md)
* [Module Overview](limen-game-framework-overview.md)