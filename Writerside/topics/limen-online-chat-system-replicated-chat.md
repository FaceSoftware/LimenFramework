# Replicated Chat

 | |
 :--- | :--- |
 **Module** | `LimenOnlineChat` |
 **Entry Point** | `ALimenChatHandler` (replicated actor) |
 **Dependencies** | `Core`, `CoreUObject`, `Engine`, `NetCore`, `UMG`, `Slate`, `SlateCore`, `DeveloperSettings`, `LimenCore`, `LimenWidgets`, `LimenOnline` |

## Overview & Problem Solved

The system gives every connected player the same text chat history. The server appends messages to one replicated actor. Unreal's fast array serialization then sends the new entries to clients instead of resending the whole array.

The history is replicated state, not a series of multicast RPCs, so a player who joins late also receives the earlier messages.

Use it for a simple, session-wide chat. It is not a fit without extra work when you need:

* Private messages, teams, or channels. Every client receives every message.
* A bounded or persistent history. The list only grows and is lost with the actor.
* Message editing or deletion. The public API only appends.
* Chat outside a game session, such as between platform friends. It only uses actor replication.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenChatHandler`](limen-online-chat-api-a-limen-chat-handler.md) | Derives from `ALimenGameplayManager`. Owns the history, replicates it, and raises the new, changed, and removed message delegates. |
 [`FChatMessage`](limen-online-chat-api-f-chat-message.md) | Fast-array item with `SenderName`, `MessageContent`, `Timestamp`, and `Id`. |
 [`FMessageArrayContainer`](limen-online-chat-api-f-message-array-container.md) | `FFastArraySerializer` that holds `TArray<FChatMessage> Items`, enables `WithNetDeltaSerializer`, and turns fast-array callbacks into handler notifications. |
 `FChatMessageDelegate` | Native multicast delegate with the signature `void(FChatMessage&)`. |
 [`ULimenChatBox`](limen-online-chat-api-u-limen-chat-box.md) | Widget derived from `ULimenMenuWidget`. Forwards history and new messages to the `MessageReceived` Blueprint event. |
 [`ULimenOnlineDeveloperSettings`](limen-online-chat-api-u-limen-online-developer-settings.md) | Holds `ChatEncryptionKey`. Nothing in this module reads it. |

The dependency between the parts goes one way. `ULimenChatBox` knows about `ALimenChatHandler`, but the handler only exposes delegates and works without any widget, for example on a dedicated server.

The system uses no Gameplay Tags, Data Assets, interfaces, or subsystems.

<warning>
<p>The source marks <code>ULimenChatBox</code> as work in progress: it "may be broken and/or partially implemented".</p>
</warning>

<!-- TODO: verify what ALimenGameplayManager and ALimenGameplayActor add (registration, lookup, tick, net settings). They belong to LimenCore and were not inspected for this page. -->

## Lifecycle & Data Flow

### Initialization

1. Nothing in the module spawns the handler. Game code must spawn `ALimenChatHandler`, or place it in a level. Spawn it on the server so that it replicates.
2. The constructor sets `bReplicates = true` and `bAlwaysRelevant = true`, so the actor is relevant to every connection.
3. `PostInitProperties` sets `ChatMessages.Owner` to the handler. The container uses this pointer to raise notifications. It is assigned here because property initialization can copy the container from an archetype.
4. `GetLifetimeReplicatedProps` registers `ChatMessages` with `DOREPLIFETIME`, with no replication condition.
5. `BeginPlay` only calls the parent implementation.

The module does not provide a way to locate the handler. Game code must keep a reference, for example a replicated property on the Game State.

### Runtime Execution

```text
Owning client                  Server                                   Remote clients
-------------                  ------                                   --------------
your Server RPC ─────────────▶ validate, build FChatMessage
                               Handler->RegisterMessage(Message)
                                 Items.Push + MarkItemDirty
                                 broadcast OnNewChatMessageReceived
                                           │
                                           └── fast-array delta ──────▶ PostReplicatedAdd: record Ids
                                                                        OnRep_ChatMessages:
                                                                          broadcast OnNewChatMessageReceived
                                                                          once per added message
```

**Writing a message.** `RegisterMessage`:

1. Copies the message to the end of `ChatMessages.Items`.
2. Calls `MarkItemDirty` on the new item so that it is replicated.
3. If `GetNetMode() != NM_Client` (standalone, listen server, or dedicated server), broadcasts `OnNewChatMessageReceived` with the stored item.

`RegisterMessage` is not an RPC and is not a `UFUNCTION`. It does not check authority. If a client calls it, the message goes only into that client's local array: it is not sent to the server and no listener is notified.

**Receiving additions on a client.** This happens in two steps:

1. The container's `PostReplicatedAdd` stores the `Id` of each added item in `PendingAddedIds`. It does not notify anyone yet.
2. `OnRep_ChatMessages` takes and clears the pending Ids, and copies the matching items out of `Items`. It counts the Ids, so messages that share an `Id` are still notified once per addition.
3. It sorts the copies by `Timestamp`, oldest first, with a stable sort.
4. It broadcasts `OnNewChatMessageReceived` once for each copy.

An update with no additions notifies no new messages. Listeners get copies, so a listener that appends to the history does not invalidate the message it received. `Items` itself is not reordered.

**Changes and removals on a client.** The container callbacks notify immediately, with a copy of the item:

 Container callback | Handler delegate | Item state |
 :--- | :--- | :--- |
 `PostReplicatedChange` | `OnChatMessageChanged` | After the change was received. |
 `PreReplicatedRemove` | `OnChatMessageRemoved` | Just before the item is removed. |

These two delegates are not raised on the authority. `ChatMessages` is private and the handler has no edit or remove function, so normal use of the public API does not trigger them.

The server does not run the replication callbacks. It is notified only through `RegisterMessage`.

**Reading the history.** `GetChatMessages()` copies `Items`, stable-sorts the copy by `Timestamp`, and returns it, oldest first. It works on the server and on clients.

**Widget binding.** `ULimenChatBox::BindChatHandler`:

1. Returns if `Handler` is not valid.
2. Removes all bindings of this widget from the handler's `OnNewChatMessageReceived`.
3. Binds a weak lambda that calls `MessageReceived`.
4. Takes a copy of the history with `GetChatMessages()` and calls `MessageReceived` once for each message.

### Teardown

The module has no `EndPlay` or `Destroyed` override and no widget teardown code. The history is destroyed with the actor.

The widget binds with `AddWeakLambda`, so the delegate does not call into a widget that has been destroyed, and the binding does not keep the widget alive.

## Decoupling & Extension Points

 Extension point | How to use it |
 :--- | :--- |
 `OnNewChatMessageReceived` | Public native delegate. Bind C++ listeners such as logging or notification sounds. It is not exposed to Blueprint. |
 `OnChatMessageChanged`, `OnChatMessageRemoved` | Public native delegates for client-side reactions to replicated changes and removals. |
 `ALimenChatHandler::RegisterMessage` | `virtual`. Override it to filter or limit messages on the server, then call `Super`. |
 `ALimenChatHandler::PostInitProperties`, `BeginPlay`, `GetLifetimeReplicatedProps` | `virtual`, for subclasses. Call `Super`. |
 `ULimenChatBox::MessageReceived` | `BlueprintImplementableEvent`. Implement it in a Widget Blueprint. A C++ subclass cannot override it. |

`ChatMessages` is `private`, so a subclass cannot trim, edit, or remove stored messages.

`FChatMessage` also has the per-item delegates `OnPreReplicatedRemove`, `OnPostReplicatedAdd`, and `OnPostReplicatedChange`. The source marks them as deprecated in favor of the handler delegates. Do not use them in new code.

## Limitations & Edge Cases

### Delivery and ordering

* `Timestamp` comes from `FDateTime::Now()`, the local clock of the machine that built the message. Build messages on the server. A clock change, such as a daylight saving transition, can change the order.
* Messages are sorted within one replication update and in `GetChatMessages()`. A listener that appends live messages receives separate updates in arrival order.
* On the authority, live notifications follow registration order. `GetChatMessages()` follows timestamp order. The two differ if messages are registered in a different order from the one they were built in.

<!-- TODO: verify in a networked session that FChatMessage::Timestamp reaches clients. The automation tests call the replication callbacks locally and do not serialize the struct over a network. -->

### Lifetime and safety

* On the authority, listeners receive a reference to an element of `ChatMessages.Items`. Calling `RegisterMessage` from inside a listener can reallocate the array and invalidate that reference. Passing the received reference straight back to `RegisterMessage` pushes an array element into its own array, which Unreal's container checks reject. Defer replies to a later tick.

<!-- BUG: RegisterMessage broadcasts a reference to an element of ChatMessages.Items, so a reentrant RegisterMessage from a listener can invalidate the reference. -->

* A client that calls `RegisterMessage` keeps a local entry that the server does not have. Do not write to the handler on clients.

<!-- TODO: verify whether a client-side MarkItemDirty can collide with replication IDs of server items. -->

* `BindChatHandler` replays the whole history every time it is called. Calling it again on the same widget does not duplicate the binding, but `MessageReceived` runs again for every old message. The widget has no event to clear its list first.
* `BindChatHandler` does not unbind the widget from a previously bound handler.
* `BindChatHandler` calls `RemoveAll(this)`, which also removes any other listener that uses the widget as its user object on that delegate.

### Scale, security, and platform

* The history has no size limit. A late joiner receives all of it.
* `GetChatMessages()` copies and sorts the whole history on each call. Each client notification pass also scans the history.
* Messages are visible to every client. The module does not validate `SenderName` or `MessageContent`, so set the sender name on the server.
* The module does not encrypt messages. `ChatEncryptionKey` has no effect on chat in this module.

<!-- TODO: verify engine fast-array and bunch size limits for a late joiner with a very long history. -->
<!-- TODO: verify whether code outside LimenOnlineChat reads ULimenOnlineDeveloperSettings::ChatEncryptionKey. -->

* The settings appear under **Project Settings > Project > Limen Online**. The class uses `Config=Limen` and does not specify `DefaultConfig`. Do not assume that an edited value is saved to `Config/DefaultLimen.ini`.

<!-- TODO: verify which ini file the Project Settings page writes ChatEncryptionKey to. -->

## Related

* [Quick Start: Replicated Chat](limen-online-chat-quickstart-replicated-chat.md)
* [Module Overview](limen-online-chat-overview.md)
