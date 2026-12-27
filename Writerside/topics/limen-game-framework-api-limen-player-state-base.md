# ALimenPlayerStateBase

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Header** | `#include "PlayerState/LimenPlayerStateBase.h"` |
 **Inherits** | `APlayerState` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenPlayerStateBase` is the Limen player-state base used by `ALimenGameModeBase` as its default `PlayerStateClass`. It currently adds only a convenience check for whether the player state is associated with a local player controller. Use it as the base for project player-state data that should remain part of Unreal's player-state lifecycle and can be queried for local ownership.

## Properties

This class declares no properties of its own.

## Functions

### `ALimenPlayerStateBase`

```cpp
explicit ALimenPlayerStateBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** `ObjectInitializer` — Unreal initializer forwarded to `APlayerState`.
* **Returns:** None.
* **Behavior:** Calls the superclass constructor and adds no additional initialization.

### `IsLocalPlayerState`

```cpp
bool IsLocalPlayerState() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** `true` when `GetPlayerController()` returns a controller and that controller's `IsLocalController()` is true; otherwise `false`.
* **Behavior:** Obtains the associated player controller and checks local-controller status, safely returning false when no controller is available.

## Lifecycle & Usage Notes

The class inherits all replication and ownership behavior from `APlayerState`; this implementation does not add custom replication properties. `IsLocalPlayerState` is a query of the currently associated controller, not an independently replicated flag.

## Related
* [Player Registry System](limen-game-framework-system-player-registry.md)
* [Quick Start: Player Registry](limen-game-framework-quickstart-player-registry.md)
* [Module Overview](limen-game-framework-overview.md)