# LimenOnlineManager Module

 |                   |                             |
 :------------------ | :-------------------------- |
 **Plugin**        | `LimenOnline`               |
 **Module**        | `LimenOnlineManager`        |
 **Type**          | `Runtime`                   |
 **Loading Phase** | `Default`                   |
 **Export Macro**  | `LIMENONLINEMANAGER_API`    |

## Overview

`LimenOnlineManager` wraps Steam lobbies (the Steamworks `ISteamMatchmaking` API) in a game-instance subsystem. It provides one system, **Steam lobby management**: create and leave a lobby, accept Steam invites, track members and their avatars, publish the host as a peer-to-peer game server, and travel to it.

<note>

The subsystem is created only when Steam is available. It does not exist on dedicated servers or in commandlets. Its header marks it as work in progress.

</note>

## Public Types

 Type                           | Header                                       | Role |
 :----------------------------- | :------------------------------------------- | :--- |
 [`ULimenSteamOnlineManager`](limen-online-manager-api-u-limen-steam-online-manager.md) | `OnlineManagers/LimenSteamOnlineManager.h` | Steam-backed `UGameInstanceSubsystem` that owns the lobby state and delegates. |
 [`ILimenOnlineManagerInterface`](limen-online-manager-api-i-limen-online-manager-interface.md) | `Interfaces/LimenOnlineManagerInterface.h` | C++ contract: create, leave, query membership, list participants. |
 [`ULimenOnlineManagerInterface`](limen-online-manager-api-u-limen-online-manager-interface.md) | `Interfaces/LimenOnlineManagerInterface.h` | Reflection counterpart of the interface (`NotBlueprintable`). |
 [`FLimenOnlineUser`](limen-online-manager-api-f-limen-online-user.md) | `Interfaces/LimenOnlineManagerInterface.h` | Participant record: nickname and avatar. |
 [`ELimenLobbyType`](limen-online-manager-api-e-limen-lobby-type.md) | `Interfaces/LimenOnlineManagerInterface.h` | Lobby visibility policy. |
 [`FLimenOnlineManagerModule`](limen-online-manager-api-f-limen-online-manager-module.md) | `LimenOnlineManager.h` | `IModuleInterface` entry point. |

The interface header also declares `FLimenLobbyDelegate`, the parameterless dynamic multicast delegate used by every lobby event.

## Systems

 System                 | What it does                                              | Documentation |
 :--------------------- | :-------------------------------------------------------- | :------------ |
 Steam Lobby Management | Lobby lifecycle, membership events, and P2P server travel | [Architecture](limen-online-manager-system-steam-lobby-management.md) · [Quick Start](limen-online-manager-quickstart-steam-lobby-management.md) |

## Module Lifecycle

`FLimenOnlineManagerModule::StartupModule()` and `ShutdownModule()` are both empty. All runtime behavior belongs to the subsystem, and its lifetime follows the `UGameInstance`.

## Module Dependencies

From `LimenOnlineManager.Build.cs`:

 Visibility | Modules |
 :--------- | :------ |
 Public     | `Core`, `CoreUObject`, `Engine`, `Steamworks` |
 Private    | `Slate`, `SlateCore`, `OnlineSubsystem`, `OnlineSubsystemUtils`, `OnlineSubsystemSteam`, `SteamSockets` |

`OnlineSubsystem` is used to check that Steam is available before the subsystem is created. The module sources include no headers from `OnlineSubsystemUtils`, `OnlineSubsystemSteam`, `SteamSockets`, `Slate`, or `SlateCore`. The lobby code calls Steamworks directly and does not use the Online Subsystem session interfaces.

## Plugin Dependencies

`LimenOnline.uplugin` declares these dependencies for the plugin as a whole, all with `Optional: false`:

* `LimenCore`
* `OnlineSubsystem`
* `OnlineSubsystemUtils`
* `OnlineSubsystemSteam`
* `SteamSockets`

`LimenOnlineManager` does not link against `LimenCore`.

## Automated Tests

`Private/Tests/LimenOnlineManagerTests.cpp` is compiled when `WITH_DEV_AUTOMATION_TESTS` is set.

 Test name                                             | Covers |
 :---------------------------------------------------- | :----- |
 `Limen.Online.Manager.Conversions`                    | Lobby-type round trips and fallback values. |
 `Limen.Online.Manager.OfflineLifecycle`               | Auto-creation matching Steam availability, empty queries, state cleanup on leave and teardown. |
 `Limen.Online.Manager.InvalidAvatarInputs`            | Rejection of invalid texture inputs. |
 `Limen.Online.Manager.CallbackLifecycle`              | Malformed events, member tracking, suppression of stale notifications. |
 `LimenStress.Online.Manager.GenerationAndTeardown`    | Repeated event bursts, teardown, and garbage collection (stress filter). |

The tests inject state and events directly. They do not validate real Steam calls, lobby creation, invites, or travel.
