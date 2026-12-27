# FLimenOnlineUser

 | |
 :--- | :--- |
 **Module** | `LimenOnlineManager` |
 **Header** | `#include "Interfaces/LimenOnlineManagerInterface.h"` |
 **Inherits** | Plain C++ struct |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FLimenOnlineUser` is the participant value type returned for lobby members. Its fields carry a display nickname and an optional Unreal avatar texture, allowing game code and reflected consumers to handle participant display data without depending directly on Steam identifier types. `ULimenSteamOnlineManager::GetLobbyParticipants()` constructs each value from the cached Steam member IDs, obtaining the persona name and creating a transient texture when a large avatar image is available.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Nickname` | `FString` | Empty string when default-constructed | `BlueprintReadOnly` | Participant display name. The Steam manager fills this from `ISteamFriends::GetFriendPersonaName` for each currently cached lobby member. |
 `Avatar` | `TObjectPtr<UTexture2D>` | Null when default-constructed | `BlueprintReadOnly` | Optional member avatar. The Steam manager sets it when Steam Friends reports an available large-avatar image and Steam Utils can provide its dimensions and RGBA data. It remains null if the image is unavailable, still loading, or texture creation fails. |

## Lifecycle & Usage Notes

This is a reflected value struct, not an object with an independent lifecycle. Its `TObjectPtr<UTexture2D>` field is tracked as a reflected object reference. The struct declares no methods or delegates. If an avatar is not yet available, the manager's `OnMemberAvatarLoaded` event can signal when to query participants again; the event itself does not mutate an already returned struct.

## Related
* [Online Manager Interface](limen-online-manager-api-i-limen-online-manager-interface.md)
* [Steam Online Manager](limen-online-manager-api-u-limen-steam-online-manager.md)
* [Steam Lobby Management](limen-online-manager-system-steam-lobby-management.md)