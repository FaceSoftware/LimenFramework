# ELimenLobbyType

 | |
 :--- | :--- |
 **Module** | `LimenOnlineManager` |
 **Header** | `#include "Interfaces/LimenOnlineManagerInterface.h"` |
 **Inherits** | Plain C++ enum with underlying type `uint8` |
 **Reflection** | `UENUM()` |

## Purpose & Role

`ELimenLobbyType` describes the visibility and access policy requested when creating a lobby. It is the backend-neutral enum used by `ILimenOnlineManagerInterface::CreateLobby` and by `ULimenSteamOnlineManager`, which maps the supported values to Steam's `ELobbyType` before calling Steam matchmaking. The enum is not marked `BlueprintType`; the manager's reflected functions use it in their C++/Unreal function declarations, but the enum itself is not declared as a Blueprint-visible type.

## Values

 Name | Underlying value | Description |
 :--- | :--- | :--- |
 `Unsupported` | `0` | Sentinel for a visibility value that is unsupported or could not be mapped. The Steam conversion helper maps unknown Steam values to this value. `CreateLobby` rejects it. |
 `Private` | `1` | Private lobby, not discoverable by other users. |
 `FriendsOnly` | `2` | Lobby visible only to friends. |
 `Public` | `3` | Publicly discoverable lobby. |
 `Invisible` | `4` | Lobby hidden from discovery. |

The values use the enum's default sequential numbering with underlying type `uint8`.

The Steam manager maps `Private`, `FriendsOnly`, `Public`, and `Invisible` to the corresponding Steam lobby types. Converting `Unsupported` back to Steam falls back to Steam's private type, although `CreateLobby` validates the requested value and does not pass `Unsupported` to the conversion during normal use.

## Lifecycle & Usage Notes

This enum has no independent lifecycle or mutable state. `CreateLobby` accepts only values from `Private` through `Invisible` and silently returns for `Unsupported` or an out-of-range value. The conversion helpers are implemented on `ULimenSteamOnlineManager`; see that API page for exact mapping behavior.

## Related
* [C++ Online Manager Interface](limen-online-manager-api-i-limen-online-manager-interface.md)
* [Steam Online Manager](limen-online-manager-api-u-limen-steam-online-manager.md)
* [Steam Lobby Management](limen-online-manager-system-steam-lobby-management.md)