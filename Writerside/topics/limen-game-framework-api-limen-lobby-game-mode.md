# ALimenLobbyGameMode

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Header** | `#include "GameMode/LimenLobbyGameMode.h"` |
 **Inherits** | `ALimenGameModeBase` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenLobbyGameMode` is a lobby-specific game-mode specialization. It inherits the Limen defaults, manager setup, pause notifications, seamless travel, and player-registry lifecycle from `ALimenGameModeBase`, and overrides `OnPostLogin` as a lobby extension point. The current override performs no work beyond calling its superclass, so projects needing lobby arrival behavior should subclass it and add that behavior there.

## Properties

This class declares no properties of its own. It inherits the properties documented for [`ALimenGameModeBase`](limen-game-framework-api-limen-game-mode-base.md).

## Functions

### `OnPostLogin`

```cpp
virtual void OnPostLogin(AController* NewPlayer) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `NewPlayer` — controller that completed login, forwarded unchanged to the superclass.
* **Returns:** None.
* **Behavior:** Calls `Super::OnPostLogin(NewPlayer)` and has no additional lobby-specific behavior in this implementation.

## Lifecycle & Usage Notes

Use this class as the game mode for a lobby map when the inherited Limen game-mode behavior is desired. Its only override currently delegates to its parent, so it does not itself configure lobby-only state or events. The base game mode's `PostLogin` registry update remains inherited independently of this `OnPostLogin` override.

## Related
* [Player Registry System](limen-game-framework-system-player-registry.md)
* [Quick Start: Player Registry](limen-game-framework-quickstart-player-registry.md)
* [`ALimenGameModeBase` API](limen-game-framework-api-limen-game-mode-base.md)
* [Module Overview](limen-game-framework-overview.md)