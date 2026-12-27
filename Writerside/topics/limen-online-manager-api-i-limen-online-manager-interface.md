# ILimenOnlineManagerInterface

 | |
 :--- | :--- |
 **Module** | `LimenOnlineManager` |
 **Header** | `#include "Interfaces/LimenOnlineManagerInterface.h"` |
 **Inherits** | None; Unreal interface contract |
 **Reflection** | `UINTERFACE(NotBlueprintable)` wrapper: `ULimenOnlineManagerInterface`; C++ interface: `ILimenOnlineManagerInterface` |

## Purpose & Role

`ILimenOnlineManagerInterface` defines the common lobby operations exposed by an online manager: create a lobby, leave it, query membership, and get participant records. The interface lets callers depend on that operation set rather than a particular backend. In this module, `ULimenSteamOnlineManager` supplies the Steamworks implementation.

The interface class itself contains only pure virtual declarations; its adjacent `.cpp` file provides no method implementations. The concrete implementation defines validation, side effects, and result details. The Unreal reflection counterpart is marked `NotBlueprintable`, while the declared operations carry `BlueprintCallable` reflection specifiers.

## Functions

### `CreateLobby(ELimenLobbyType Type, int32 MaxMembers)`
```cpp
virtual void CreateLobby(ELimenLobbyType Type, int32 MaxMembers) = 0;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`; pure virtual C++ method.
* **Parameters:**
  * `Type` — Requested lobby visibility policy.
  * `MaxMembers` — Requested maximum lobby membership. The interface itself imposes no range; validation belongs to the implementation.
* **Returns:** None.
* **Behavior:** Declares the operation for requesting lobby creation. This interface has no body and defines no completion mechanism; implementations determine how creation is performed and reported.

### `LeaveLobby()`
```cpp
virtual void LeaveLobby() = 0;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`; pure virtual C++ method.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Declares leaving the current lobby, if any. The interface does not specify backend calls or state-clearing details.

### `IsInLobby()`
```cpp
virtual bool IsInLobby() = 0;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`; pure virtual C++ method.
* **Parameters:** None.
* **Returns:** A boolean supplied by the implementation to indicate current lobby membership.
* **Behavior:** Declares a membership query; the interface has no implementation or stored state.

### `GetLobbyParticipants()`
```cpp
virtual TArray<FLimenOnlineUser> GetLobbyParticipants() = 0;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`; pure virtual C++ method.
* **Parameters:** None.
* **Returns:** An array of participant records; the declaration documents an empty array when no participants are available.
* **Behavior:** Declares retrieval of the lobby participant records. The interface does not specify which participant fields a backend can populate.

## Lifecycle & Usage Notes

Implementations provide all four operations; there is no state or lifecycle owned by the interface. `ULimenSteamOnlineManager` is the implementation in this module and implements the methods through Steamworks. The separate `ULimenOnlineManagerInterface` reflection type is required by Unreal's interface system; it is not itself the implementation contract to subclass for C++ behavior.

## Related
* [Reflection Wrapper](limen-online-manager-api-u-limen-online-manager-interface.md)
* [Steam Online Manager](limen-online-manager-api-u-limen-steam-online-manager.md)
* [Steam Lobby Management](limen-online-manager-system-steam-lobby-management.md)
* [Quick Start: Steam Lobby Management](limen-online-manager-quickstart-steam-lobby-management.md)