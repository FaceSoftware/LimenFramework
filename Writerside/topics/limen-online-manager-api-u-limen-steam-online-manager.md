# ULimenSteamOnlineManager

 | |
 :--- | :--- |
 **Module** | `LimenOnlineManager` |
 **Header** | `#include "OnlineManagers/LimenSteamOnlineManager.h"` |
 **Inherits** | `UGameInstanceSubsystem`, `ILimenOnlineManagerInterface` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenSteamOnlineManager` is the concrete Steamworks implementation of the online-manager contract. As a `UGameInstanceSubsystem`, it owns the current lobby identifier, host flag, member identifiers, assigned game-server identifier, and callback lifecycle for the lifetime of its game instance. It exposes lobby operations to C++ and Blueprints and translates Steam lobby callbacks into lobby state and multicast events.

The subsystem talks directly to Steamworks matchmaking, friends, user, and utility interfaces. It does not delegate lobby creation to Unreal's Online Subsystem session API. Use the interface for code that should depend on lobby operations rather than Steam-specific behavior; use this class when Steam lobby operations, P2P server publication, or Steam travel are intended.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnLobbyCreated` | `FLimenLobbyDelegate` | Empty multicast delegate | `BlueprintAssignable` | Broadcast on the game thread after a valid Steam lobby-created callback reports success and the manager stores the new lobby ID and host state. Failed or invalid creation callbacks do not broadcast. |
 `OnLobbyJoined` | `FLimenLobbyDelegate` | Empty multicast delegate | `BlueprintAssignable` | Broadcast after a valid successful lobby-entry callback; the manager stores the lobby and refreshes the member ID list first. |
 `OnLobbyGameServerSet` | `FLimenLobbyDelegate` | Empty multicast delegate | `BlueprintAssignable` | Broadcast after a valid game-server assignment callback for the current lobby, or after a successful join discovers an already-assigned valid server ID; the ID is stored first. |
 `OnLobbyMemberUpdated` | `FLimenLobbyDelegate` | Empty multicast delegate | `BlueprintAssignable` | Broadcast after a valid membership-change callback for the current lobby and a valid changed user ID. Recognized enter/leave/disconnect/kick/ban states update the cached member IDs before notification. |
 `OnMemberDataUpdated` | `FLimenLobbyDelegate` | Empty multicast delegate | `BlueprintAssignable` | Broadcast when a valid persona-state callback refers to a currently cached lobby member. |
 `OnMemberAvatarLoaded` | `FLimenLobbyDelegate` | Empty multicast delegate | `BlueprintAssignable` | Broadcast when Steam reports an avatar image loaded for a currently cached lobby member. |

## Functions

### `FromSteamLobbyType(ELobbyType Type)`
```cpp
static ELimenLobbyType FromSteamLobbyType(ELobbyType Type);
```
* **Specifiers:** `C++ only` (`static`)
* **Parameters:**
  * `Type` — A Steamworks lobby visibility value.
* **Returns:** The corresponding `ELimenLobbyType`; unknown Steam values map to `ELimenLobbyType::Unsupported`.
* **Behavior:** Maps Steam `Private`, `FriendsOnly`, `Public`, and `Invisible` values to the matching Limen values.

### `FromLimenLobbyType(ELimenLobbyType Type)`
```cpp
static ELobbyType FromLimenLobbyType(ELimenLobbyType Type);
```
* **Specifiers:** `C++ only` (`static`)
* **Parameters:**
  * `Type` — A Limen lobby visibility value.
* **Returns:** The corresponding Steamworks `ELobbyType`.
* **Behavior:** Maps `Private`, `FriendsOnly`, `Public`, and `Invisible` to the matching Steamworks value. `Unsupported` and any other unmatched value fall back to Steam's private lobby type.

### `ULimenSteamOnlineManager()`
```cpp
ULimenSteamOnlineManager();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Clears the current lobby ID and initializes the host flag to `false`.

### `ShouldCreateSubsystem(UObject* Outer) const`
```cpp
virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
```
* **Specifiers:** `C++ only`; overrides `UGameInstanceSubsystem::ShouldCreateSubsystem`.
* **Parameters:**
  * `Outer` — The object considered by Unreal during subsystem creation; passed to the superclass check.
* **Returns:** `false` if the superclass rejects creation, the process is a dedicated server or commandlet, or the Steam interfaces are unavailable; otherwise `true`.
* **Behavior:** First honors `UGameInstanceSubsystem::ShouldCreateSubsystem`, then rejects dedicated servers and commandlets. It checks for the Steam Online Subsystem, `SteamUser()`, and `SteamMatchmaking()`; SteamAPI initialization itself is owned by `OnlineSubsystemSteam`.

### `Initialize(FSubsystemCollectionBase& Collection)`
```cpp
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
```
* **Specifiers:** `C++ only`; overrides `UGameInstanceSubsystem::Initialize`.
* **Parameters:**
  * `Collection` — The subsystem dependency collection, forwarded to the superclass.
* **Returns:** None.
* **Behavior:** Calls the superclass, marks callbacks active, increments the callback-generation counter, and registers the seven manual Steam callbacks for lobby creation, lobby entry, invite acceptance, membership, persona data, avatar readiness, and game-server assignment.

### `Deinitialize()`
```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** `C++ only`; overrides `UGameInstanceSubsystem::Deinitialize`.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Locks callback-shared state, disables callbacks, increments the generation to invalidate queued work, unregisters all seven Steam callbacks, clears lobby/server/member state and the host flag, clears the deferred travel timer if a world is available, then calls the superclass.

### `SetLobbyGameServerP2P()`
```cpp
virtual void SetLobbyGameServerP2P();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Online Manager|Steam")`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Under the callback-state lock, returns without action unless callbacks are active, a current lobby exists, and both Steam matchmaking and user interfaces are available. Otherwise, assigns the local Steam user's ID to the lobby as its game server with both connection ports set to `0`.

### `ConnectToGameServer()`
```cpp
virtual void ConnectToGameServer();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Online Manager|Steam")`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Returns unless callbacks are active, the current lobby and assigned server IDs are valid, the world has a first player controller, and the local Steam user is not the assigned server. It clears any existing travel timer and immediately calls that controller's `ClientTravel` with the absolute URL `Steam.<server-id>`.

### `CreateLobby(ELimenLobbyType Type, int32 MaxMembers)`
```cpp
virtual void CreateLobby(ELimenLobbyType Type, int32 MaxMembers) override;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Online Manager|Steam")`
* **Parameters:**
  * `Type` — Lobby visibility; only values from `Private` through `Invisible` are accepted.
  * `MaxMembers` — Requested capacity; accepted range is 1 through 250 inclusive.
* **Returns:** None.
* **Behavior:** Under the state lock, returns if callbacks are inactive, capacity or visibility is out of range, or Steam matchmaking is unavailable. Otherwise, converts the visibility and calls Steam matchmaking's `CreateLobby`. Creation completion is asynchronous and is reported through `OnLobbyCreated` only for a valid successful callback.

### `LeaveLobby()`
```cpp
virtual void LeaveLobby() override;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Online Manager|Steam")`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** If callbacks are active and the current lobby is valid, asks Steam matchmaking to leave it when that interface is available. Regardless of whether that Steam call occurs, increments the generation, clears the lobby/server/member IDs and host flag, and cancels the travel timer when a world is available.

### `IsInLobby()`
```cpp
virtual bool IsInLobby() override;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Online Manager|Steam")`
* **Parameters:** None.
* **Returns:** Whether the stored lobby ID is valid.
* **Behavior:** Checks the current lobby ID under the callback-state lock.

### `IsLobbyHost()`
```cpp
virtual bool IsLobbyHost();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Online Manager|Steam")`
* **Parameters:** None.
* **Returns:** The stored host flag.
* **Behavior:** Reads the host flag under the callback-state lock. The flag is set after successful lobby creation and cleared when leaving, deinitializing, or switching to a different joined lobby.

### `GetLobbyParticipants()`
```cpp
virtual TArray<FLimenOnlineUser> GetLobbyParticipants() override;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Online Manager|Steam")`
* **Parameters:** None.
* **Returns:** One participant record for each cached lobby member, or an empty array if callbacks are inactive, there is no valid current lobby, or Steam friends/utilities interfaces are unavailable.
* **Behavior:** Under the state lock, iterates cached member IDs and fills each record's nickname from Steam Friends. For an available large avatar image, it reads the image dimensions and RGBA pixels through Steam Utils and creates a transient `UTexture2D`; unavailable or still-loading avatars leave `Avatar` null. Texture creation rejects null data, nonpositive or over-16384 dimensions, and byte counts exceeding `MAX_int32`.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnLobbyCreated` | `FLimenLobbyDelegate()` | A valid Steam creation callback reports success; the lobby ID and host state have been updated. |
 `OnLobbyJoined` | `FLimenLobbyDelegate()` | A valid Steam entry callback reports success; the current lobby and its member IDs have been refreshed. |
 `OnLobbyGameServerSet` | `FLimenLobbyDelegate()` | A valid game-server assignment callback matches the current lobby and contains a valid server ID, or a successful lobby join finds an already-assigned valid server ID. |
 `OnLobbyMemberUpdated` | `FLimenLobbyDelegate()` | A valid membership-change callback identifies the current lobby and a valid changed member. |
 `OnMemberDataUpdated` | `FLimenLobbyDelegate()` | A persona-state callback identifies a member currently in the cached member list. |
 `OnMemberAvatarLoaded` | `FLimenLobbyDelegate()` | An avatar-loaded callback identifies a member currently in the cached member list. |

Steam callback handlers queue these notifications onto the game thread. The queued work uses a weak manager reference and generation/lobby checks, so work for a deinitialized manager or superseded lobby is discarded.

## Lifecycle & Usage Notes

Unreal owns this game-instance subsystem when its creation predicate succeeds: the Steam Online Subsystem and Steam user/matchmaking interfaces must be available, and the process must not be a dedicated server or commandlet. `Initialize` activates and registers seven manual Steam callbacks. `Deinitialize` disables callbacks, invalidates queued work, unregisters them, clears lobby/server/member state and the host flag, and clears the travel timer.

Lobby methods and Steam callback handlers use `CallbackDataSection` to protect callback-shared state. Delegate broadcasts are deferred to the game thread and discarded if the weak manager reference, callback generation, or lobby no longer matches. The invite-accepted callback also queues `JoinLobby` onto the game thread and checks the captured generation before joining. `ConnectToGameServer` requires a world with a first player controller and an assigned server; it immediately issues absolute client travel unless the local user is the server.

Steam lobby operations require working Steamworks interfaces. `CreateLobby` silently rejects capacity outside 1–250 and visibility values outside `Private` through `Invisible`. `GetLobbyParticipants` populates nicknames and attempts to create textures from available large avatars; a null avatar can mean no image is available yet. `OnMemberAvatarLoaded` signals availability for a cached member, but callers must query participants again to obtain an updated texture. The stored `TravelTimer` is cleared on travel, leave, and teardown; the current implementation does not schedule it.

## Related
* [Steam Lobby Management](limen-online-manager-system-steam-lobby-management.md)
* [Quick Start: Steam Lobby Management](limen-online-manager-quickstart-steam-lobby-management.md)
* [Online Manager Interface](limen-online-manager-api-i-limen-online-manager-interface.md)
* [FLimenOnlineUser](limen-online-manager-api-f-limen-online-user.md)
* [Module Overview](limen-online-manager-overview.md)