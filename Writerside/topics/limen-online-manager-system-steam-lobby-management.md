# Steam Lobby Management

 |                  | |
 :----------------- | :--- |
 **Module**       | `LimenOnlineManager` |
 **Entry Point**  | `ULimenSteamOnlineManager` (`UGameInstanceSubsystem`) |
 **Dependencies** | Public: `Core`, `CoreUObject`, `Engine`, `Steamworks`. Private: `OnlineSubsystem`, `OnlineSubsystemUtils`, `OnlineSubsystemSteam`, `SteamSockets`, `Slate`, `SlateCore`. |

## Overview & Problem Solved

Steam lobbies are driven by asynchronous Steamworks callbacks that can arrive off the game thread, late, or for a lobby you have already left. This system puts them behind one subsystem that:

* keeps the current lobby, its members, the assigned game server, and the host flag;
* exposes Blueprint-callable lobby operations;
* returns member nicknames and avatar textures;
* re-broadcasts Steam events as parameterless dynamic delegates on the game thread;
* discards notifications that became stale because of leaving, switching lobbies, or teardown;
* publishes the local user as a peer-to-peer game server and travels clients to it.

Because it is a `UGameInstanceSubsystem`, lobby state survives level travel.

Use it for invite-based or friends-list-based Steam co-op. It is **not** a general session layer: it has no lobby search, no public join-by-ID function, no lobby or member metadata, and no platform other than Steam. The lobby code calls Steamworks directly and does not use the Online Subsystem session interfaces.

<warning>

The class is marked in its header as **work in progress**: it may be broken or partially implemented. Read [Limitations](#limitations-edge-cases) before relying on it.

</warning>

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenSteamOnlineManager`](limen-online-manager-api-u-limen-steam-online-manager.md) | Owns lobby state, registers Steam callbacks, implements the operations, and exposes the delegates. |
 [`ILimenOnlineManagerInterface`](limen-online-manager-api-i-limen-online-manager-interface.md) | Contract for the basic operations: `CreateLobby`, `LeaveLobby`, `IsInLobby`, `GetLobbyParticipants`. |
 [`FLimenOnlineUser`](limen-online-manager-api-f-limen-online-user.md) | Value returned per participant (`Nickname`, `Avatar`). |
 `ELimenLobbyType` | `Unsupported`, `Private`, `FriendsOnly`, `Public`, `Invisible`. |
 `FLimenLobbyDelegate` | Delegate type shared by all six events. |

### Operations

 Function | Preconditions (otherwise it silently does nothing or returns empty) | Effect |
 :--- | :--- | :--- |
 `CreateLobby` | Callbacks active, `1 <= MaxMembers <= 250`, `Type` from `Private` to `Invisible`, matchmaking interface available | Asks Steam to create a lobby. |
 `LeaveLobby` | None | Leaves the Steam lobby if callbacks are active and one is set. Always starts a new callback generation and clears local state. |
 `IsInLobby` | None | Returns whether the stored lobby ID is valid. |
 `IsLobbyHost` | None | Returns the stored host flag. Not part of the interface. |
 `GetLobbyParticipants` | Callbacks active, in a lobby, `SteamFriends()` and `SteamUtils()` available | Returns one record per tracked member. |
 `SetLobbyGameServerP2P` | Callbacks active, in a lobby, matchmaking and user interfaces available | Sets the lobby's game server to the local Steam ID (IP `0`, port `0`). |
 `ConnectToGameServer` | Callbacks active, in a lobby, game server known and not the local user, a world with a first player controller | Calls `ClientTravel` to the game server. |

`SetLobbyGameServerP2P` does not check `IsLobbyHost()`. Guard the call yourself.

### Lobby Type Mapping

 `ELimenLobbyType` | Steam `ELobbyType` |
 :--- | :--- |
 `Private` | `k_ELobbyTypePrivate` |
 `FriendsOnly` | `k_ELobbyTypeFriendsOnly` |
 `Public` | `k_ELobbyTypePublic` |
 `Invisible` | `k_ELobbyTypeInvisible` |

The static `FromLimenLobbyType` maps `Unsupported` and out-of-range values to Private. The static `FromSteamLobbyType` maps any other Steam value to `Unsupported`.

## Lifecycle & Data Flow

### Initialization

1. The constructor clears the lobby ID and host flag.
2. `ShouldCreateSubsystem` returns `false` if the parent check fails, or on a dedicated server or in a commandlet. Otherwise it returns `true` only if the Steam online subsystem, `SteamUser()`, and `SteamMatchmaking()` are all available.
3. `Initialize` marks callbacks active, increments the generation counter, and registers seven manual Steam callbacks.

When Steam is unavailable the subsystem does not exist, so `GetSubsystem<ULimenSteamOnlineManager>()` returns `nullptr`.

The module never calls `SteamAPI_Init` or `SteamAPI_RunCallbacks`. It relies on `OnlineSubsystemSteam` to initialize Steam, and on the engine side to pump callbacks.

<!-- TODO: verify OnlineSubsystemSteam initialization timing and callback-pump thread for the target engine version; engine sources are outside this module. -->

### Runtime Execution

 Steam callback | Accepted when | State change | Result |
 :--- | :--- | :--- | :--- |
 `LobbyCreated_t` | Valid lobby ID, result `k_EResultOK` | If the lobby differs: leaves the previous one, new generation, clears game server and members. Stores the ID and sets the host flag | `OnLobbyCreated` |
 `LobbyEnter_t` | Valid lobby ID, response success, matchmaking available | If the lobby differs: leaves the previous one, new generation, clears game server and host flag. Always stores the ID, rebuilds the member list, and reads the lobby's game server | `OnLobbyJoined`, then `OnLobbyGameServerSet` if a server is already set |
 `GameLobbyJoinRequested_t` | Valid lobby ID | None directly | Calls `JoinLobby` on the game thread |
 `LobbyChatUpdate_t` | Matches the current lobby, valid changed user | Adds on *Entered*; removes on *Left*, *Disconnected*, *Kicked*, *Banned* | `OnLobbyMemberUpdated` |
 `PersonaStateChange_t` | User is a tracked member | None | `OnMemberDataUpdated` |
 `AvatarImageLoaded_t` | User is a tracked member | None | `OnMemberAvatarLoaded` |
 `LobbyGameCreated_t` | Matches the current lobby, valid game-server Steam ID | Stores the game server ID | `OnLobbyGameServerSet` |

Failed creation or entry produces no delegate and no log message, and keeps the current lobby.

**Host flow.** `CreateLobby` leads to `LobbyCreated_t`, which sets the lobby and host flag. Steam also sends `LobbyEnter_t` to the creator, and only that handler fills the member list. Both handlers reach the same final state in either order. Rely on `IsLobbyHost()` from `OnLobbyCreated` onwards, and on the participant list from `OnLobbyJoined` onwards.

**Invited-client flow.** Accepting an invite (or joining through the friends list while the game is running) raises `GameLobbyJoinRequested_t`. The manager calls `JoinLobby`, and the following `LobbyEnter_t` produces `OnLobbyJoined`. The current lobby is left only after the new one is entered successfully.

**Late joiners.** A server published before a member joined raises no new `LobbyGameCreated_t` for that member. `LobbyJoined` therefore calls `GetLobbyGameServer` and, if the returned Steam ID is valid, stores it and raises `OnLobbyGameServerSet`.

**Notification delivery.** Handlers lock `CallbackDataSection`, update state, and call `QueueNotification`. That posts a game-thread task which holds a weak pointer, the generation, and the lobby ID. The delegate is broadcast only if the manager still exists, callbacks are active, and both values are unchanged. Events are therefore always asynchronous and carry no payload; query the manager for current state.

The generation changes in `Initialize`, `Deinitialize`, `LeaveLobby`, and when `LobbyCreated_t` or `LobbyEnter_t` reports a different lobby. A pending invite join is also dropped if the generation changes before its task runs.

### Participants and Avatars

`GetLobbyParticipants` walks the tracked member IDs on every call:

1. `Nickname` is set from `GetFriendPersonaName`.
2. `GetLargeFriendAvatar` returns an image handle. A value of `0` (no avatar) or `-1` (still loading) leaves `Avatar` null.
3. For a positive handle, the RGBA pixels are copied into a new transient `PF_R8G8B8A8` texture.

`OnMemberAvatarLoaded` signals that you can query again to get an avatar that was still loading. Textures are not cached: each call creates new ones.

### Travel to the Game Server

`ConnectToGameServer` builds the URL `Steam.<GameServerSteamID>` and immediately calls `ClientTravel(URL, TRAVEL_Absolute)` on the world's first player controller. It does nothing if the game server ID equals the local Steam ID, because a peer-to-peer host must not travel to itself. It does not wait, retry, or report the outcome.

The class still declares a `TravelTimer` handle, which is cleared before travel and on teardown but is never set.

### Teardown

`Deinitialize` locks the shared state, marks callbacks inactive, increments the generation, unregisters all seven callbacks, clears lobby state, and clears the travel timer. Calling it twice is safe.

It does **not** call Steam's `LeaveLobby`. Call `LeaveLobby()` yourself before the game instance shuts down if Steam membership should end at that point.

<!-- TODO: verify whether Deinitialize intentionally leaves the Steam lobby membership in place. -->

## Decoupling & Extension Points

* **Interface.** Gameplay code can depend on `ILimenOnlineManagerInterface` for the four basic operations. Delegates, host queries, and server travel exist only on the concrete class.
* **Subclassing.** The class is exported, and these functions are `virtual`: `CreateLobby`, `LeaveLobby`, `IsInLobby`, `IsLobbyHost`, `GetLobbyParticipants`, `SetLobbyGameServerP2P`, `ConnectToGameServer`, and `ShouldCreateSubsystem`. Lobby state and Steam handlers are `private`, so an override can wrap behavior but cannot read the lobby or server ID. Note that Unreal creates game-instance subsystems per class, so a subclass runs **alongside** the base class, not instead of it. Both instances register Steam callbacks.
* **Delegates.** All six events are `BlueprintAssignable`.
* **Blueprint.** The operations are `BlueprintCallable`, but `ELimenLobbyType` is not declared `BlueprintType`, and the static converters are C++ only.
* There are no `BlueprintNativeEvent` hooks, Gameplay Tags, or Developer Settings.

<!-- TODO: verify that other modules can link Cast<ILimenOnlineManagerInterface> / Implements<ULimenOnlineManagerInterface>: the UINTERFACE has neither MinimalAPI nor LIMENONLINEMANAGER_API. -->
<!-- TODO: verify how ELimenLobbyType (not BlueprintType) appears on the CreateLobby Blueprint pin. -->

## Limitations & Edge Cases {id="limitations-edge-cases"}

### Lobby State

* **Leaving cannot cancel a pending request.** `LobbyCreated_t` and `LobbyEnter_t` do not check whether `LeaveLobby` was called after the request was sent, so the lobby is still adopted when the result arrives.
* **Removal of the local user is not handled.** A kick, ban, or disconnect of the local user removes them from the member list but leaves the lobby ID set, so `IsInLobby()` stays `true`.
* **No host migration.** The host flag is set only by creating a lobby. If Steam assigns a new owner, `IsLobbyHost()` stays `false` for that user.
* **No leave event.** `LeaveLobby` broadcasts nothing.

<!-- BUG: LeaveLobby does not cancel a pending CreateLobby/JoinLobby; LobbyCreated and LobbyJoined adopt the lobby when the result arrives -->
<!-- BUG: LobbyMemberUpdated does not clear the lobby when the local user is kicked, banned or disconnected -->
<!-- BUG: bIsLobbyHost is not updated when Steam transfers lobby ownership -->

### Game Server and Travel

* **Every call travels.** `ConnectToGameServer` does not check whether the client is already connected. Calling it again reconnects.
* **Repeated events.** `OnLobbyGameServerSet` can fire again when the host republishes the server.
* **No failure event.** A failed connection is reported only through the engine's own travel and network error handling.
* **No unpublish or getter.** The module cannot clear a published game server, and does not expose the stored server ID.

### Participants and Events

* **Avatar lifetime.** Keep the returned `FLimenOnlineUser` records in a `UPROPERTY`, or reference the textures some other way, or garbage collection can destroy them.
* **Query cost.** Avoid calling `GetLobbyParticipants` every frame: it allocates a texture per available avatar.
* **`OnMemberDataUpdated` means persona changes** (such as name or status). Lobby member metadata changes are not observed, despite the header comment.
* **Launch-from-invite is not handled.** The module does not read Steam's `+connect_lobby` launch argument used when the game was not already running.

### Threading, Replication, and Platforms

* Public operations and Steam handlers lock `CallbackDataSection`. Delegates fire on the game thread. The queued game-thread tasks read the generation and lobby ID without the lock.
* Call `GetLobbyParticipants` (creates textures), `ConnectToGameServer` (uses the world), and `LeaveLobby` (uses the timer manager) from the game thread.
* Nothing is replicated. Each process tracks its own view of the lobby.
* The public header includes Steamworks headers without a platform guard.

## Related

* [Quick Start: Steam Lobby Management](limen-online-manager-quickstart-steam-lobby-management.md)
* [Module Overview](limen-online-manager-overview.md)
