# ELevelOpenContext

| |
:--- | :--- |
**Module** | `LimenLevels` |
**Header** | `#include "Subsystems/LimenLevelManagerSubsystem.h"` |
**Inherits** | `uint8` (scoped enum) |
**Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

`ELevelOpenContext` selects the travel path used by `ULimenLevelManagerSubsystem` when it opens a map. `Local` requests offline map travel, while `Server` requests server travel on the current world. `Connect` is reserved in this enum but is not a supported level-opening context: the subsystem logs a warning and does not travel; use `ConnectToServer()` to join a server by address. The enum is Blueprint-visible and is accepted by `OpenGameLevel()`, `OpenLevel()`, and `OpenLevelWithGameMode()`.

## Properties

This enum has no properties.

## Functions

This enum declares no functions.

## Values

Name | Description |
:--- | :--- |
`Local` | Open the map locally for offline play. |
`Connect` | Unsupported for opening a level; logs a warning. Use `ConnectToServer()` with a server address instead. |
`Server` | Change the level on an existing server using server travel. |

## Lifecycle & Usage Notes

The underlying type is `uint8`. `Local`, the first enumerator, has the implicit value zero and is the default context for the subsystem's level-opening methods. In the subsystem's dispatch, `Connect` only emits a warning; it does not call client travel. `Server` calls the server-travel path. This enum selects the travel mechanism—it does not itself validate or load the target map.

## Related

* [Level Travel](limen-levels-system-level-travel.md)
* [Quick Start: Level Travel](limen-levels-quickstart-level-travel.md)
* [Module Overview](limen-levels-overview.md)
* [`ULimenLevelManagerSubsystem`](limen-levels-api-ulimen-level-manager-subsystem.md)