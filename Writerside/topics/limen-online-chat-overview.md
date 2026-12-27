# LimenOnlineChat

 | |
 :--- | :--- |
 **Plugin** | `LimenOnline` |
 **Module Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Module Class** | `FLimenOnlineChatModule` |

## Overview

`LimenOnlineChat` provides a small replicated text chat for Unreal multiplayer games. An actor, `ALimenChatHandler`, stores the message history in a fast array and replicates it to clients. It raises native delegates for new, changed, and removed messages. A widget base class, `ULimenChatBox`, forwards the messages to Blueprint for display. The source marks this widget as work in progress.

The module covers storage, replication, and local notification. The game that uses it must provide:

* Spawning the chat handler on the server and giving clients a way to find it.
* The client-to-server request (Server RPC) that sends a message.
* Validation, rate limiting, length limits, moderation, and channels.
* The chat UI layout and text input.

The module's startup and shutdown functions are empty. It registers nothing when it loads.

## Dependencies

 Scope | Modules (from `LimenOnlineChat.Build.cs`) |
 :--- | :--- |
 Public | `Core`, `NetCore`, `DeveloperSettings`, `LimenCore`, `LimenOnline`, `LimenWidgets` |
 Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `UMG` |

No source file in this module includes a header from `LimenOnline`, although the module is declared as a public dependency.

`Engine` and `UMG` are private dependencies, but the public headers use their types. A module that includes those headers should list `Engine` and `UMG` in its own `.Build.cs`.

The `LimenOnline` plugin also enables these plugins: `LimenCore`, `OnlineSubsystem`, `OnlineSubsystemUtils`, `OnlineSubsystemSteam`, and `SteamSockets`. The chat code itself calls no online subsystem or Steam API. It uses standard Unreal actor replication.

## Systems

 System | Description | Quick Start |
 :--- | :--- | :--- |
 [Replicated Chat](limen-online-chat-system-replicated-chat.md) | Server-written message history, replication to clients, message notifications, and widget binding. | [Set up Replicated Chat](limen-online-chat-quickstart-replicated-chat.md) |

## API Reference

 Type | Header | Role |
 :--- | :--- | :--- |
 [`ALimenChatHandler`](limen-online-chat-api-a-limen-chat-handler.md) | `Actors/LimenChatHandler.h` | Replicated actor that owns the chat history. |
 [`FChatMessage`](limen-online-chat-api-f-chat-message.md) | `Actors/LimenChatHandler.h` | One chat message. |
 [`FMessageArrayContainer`](limen-online-chat-api-f-message-array-container.md) | `Actors/LimenChatHandler.h` | Fast-array container for the messages. |
 [`ULimenChatBox`](limen-online-chat-api-u-limen-chat-box.md) | `UMG/LimenChatBox.h` | Widget base class that displays messages. |
 [`ULimenOnlineDeveloperSettings`](limen-online-chat-api-u-limen-online-developer-settings.md) | `Developer/LimenOnlineDeveloperSettings.h` | Project settings for the chat integration. |
 [`FLimenOnlineChatModule`](limen-online-chat-api-f-limen-online-chat-module.md) | `LimenOnlineChat.h` | Module entry point. |

`Actors/LimenChatHandler.h` also declares the multicast delegate type `FChatMessageDelegate`.

## Automation Tests

The tests are in `Private/Tests/LimenChatHandlerTests.cpp` and compile when `WITH_DEV_AUTOMATION_TESTS` is set.

 Test | What it checks |
 :--- | :--- |
 `Limen.Online.Chat.LocalRegistrationNotifiesListeners` | Standalone registration stores one message, notifies once, and `GetChatMessages()` returns a copy. |
 `Limen.Online.Chat.ReplicationNotificationHandlesEmptyAndSortedHistory` | An update without additions does not notify, one added message notifies once even if it is not the newest, and the history is returned oldest first. |
 `Limen.Online.Chat.ReplicationNotifiesEveryAddedMessage` | Every message added in one update notifies once, in timestamp order. |
 `Limen.Online.Chat.ReplicationNotifiesChangesAndRemovals` | The container callbacks raise `OnChatMessageChanged` and `OnChatMessageRemoved` with the affected message. |
 `LimenPerformance.Online.Chat.HistoryScaling` | Timing for registration, history copy, and batch notification with 16, 256, and 4096 messages. Also checks message counts and order. |

The tests use transient worlds, and the replication tests call the callbacks directly. None of them sends data over a network, and none covers `ULimenChatBox`.
