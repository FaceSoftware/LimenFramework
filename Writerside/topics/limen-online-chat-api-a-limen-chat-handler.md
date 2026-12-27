# ALimenChatHandler

 | |
 :--- | :--- |
 **Module** | `LimenOnlineChat` |
 **Header** | `#include "Actors/LimenChatHandler.h"` |
 **Inherits** | `ALimenGameplayManager` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenChatHandler` owns the chat history and replicates it as a Fast Array. Game code registers messages with `RegisterMessage` and can obtain an oldest-first copy with `GetChatMessages`. Native multicast delegates expose locally registered or newly replicated messages, as well as replicated changes and removals. [`ULimenChatBox`](limen-online-chat-api-u-limen-chat-box.md) can bind to the new-message delegate to forward messages to a Blueprint widget.

The handler does not implement a client-to-server send RPC, message validation, moderation, persistence, or UI construction. The game must arrange for the actor to be created on the server and discoverable by clients. Its constructor enables actor replication and always-relevant networking.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnNewChatMessageReceived` | `FChatMessageDelegate` | No listeners | Native multicast delegate | Broadcast with a message when it is registered outside client net mode, and when `OnRep_ChatMessages` processes messages added by replication. |
 `OnChatMessageChanged` | `FChatMessageDelegate` | No listeners | Native multicast delegate | Broadcast with a copy of each entry changed through the replicated Fast Array callback. The header documents this as not raised on authority. |
 `OnChatMessageRemoved` | `FChatMessageDelegate` | No listeners | Native multicast delegate | Broadcast with a copy of each entry immediately before replicated removal. The header documents this as not raised on authority. |
 `ChatMessages` | `FMessageArrayContainer` | Empty | `UPROPERTY(ReplicatedUsing=OnRep_ChatMessages)`; private | Replicated Fast Array that contains the chat history. The handler associates itself with this container in `PostInitProperties`. |

`FChatMessageDelegate` is a native multicast delegate with signature `void(FChatMessage& Message)`. The changed and removed notifications pass local copies from the container callbacks; the new-message broadcast passes a reference to the stored or collected message for the duration of the broadcast.

## Functions

### `ALimenChatHandler`

```cpp
explicit ALimenChatHandler(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ `explicit` constructor
* **Parameters:**
  * `ObjectInitializer` — Unreal object construction parameters; defaults to `FObjectInitializer::Get()`.
* **Returns:** A handler actor.
* **Behavior:** Calls the parent constructor, enables replication with `bReplicates = true`, and sets `bAlwaysRelevant = true`.

### `PostInitProperties`

```cpp
virtual void PostInitProperties() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the parent implementation and assigns this actor to `ChatMessages.Owner`. The assignment occurs after property initialization so an archetype copy cannot leave the container pointing at another owner.

### `BeginPlay`

```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls only `Super::BeginPlay()`; the chat handler performs no additional begin-play setup.

### `GetLifetimeReplicatedProps`

```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** C++ override
* **Parameters:**
  * `OutLifetimeProps` — Unreal's output list of replicated property lifetime settings.
* **Returns:** Nothing.
* **Behavior:** Calls the parent implementation and registers `ChatMessages` with `DOREPLIFETIME`.

### `RegisterMessage`

```cpp
virtual void RegisterMessage(const FChatMessage& InMessage);
```
* **Specifiers:** C++ virtual method; not a `UFUNCTION`
* **Parameters:**
  * `InMessage` — Message to append to the history.
* **Returns:** Nothing.
* **Behavior:** Copies the message onto the end of `ChatMessages.Items` and calls `MarkItemDirty` on the appended item. If the actor's net mode is not `NM_Client`, it broadcasts `OnNewChatMessageReceived` immediately with that stored item. It does not itself send a client request to the server or enforce authority; callers must route and validate submissions appropriately.

### `GetChatMessages`

```cpp
TArray<FChatMessage> GetChatMessages() const;
```
* **Specifiers:** C++ method; not a `UFUNCTION`
* **Parameters:** None.
* **Returns:** A copy of the message history sorted oldest first by timestamp. The stable sort preserves existing relative order for equal timestamps.
* **Behavior:** Copies the current `Items` array and sorts the copy; the replicated storage order is not modified.

### `OnRep_ChatMessages`

```cpp
void OnRep_ChatMessages();
```
* **Specifiers:** `UFUNCTION()`; private replication notification
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Counts the IDs buffered by `FMessageArrayContainer::PostReplicatedAdd`, clears that buffer, then scans the current array backwards and collects matching entries up to each ID's pending count. It reverses and stable-sorts the collected copies by timestamp, then broadcasts `OnNewChatMessageReceived` once for each. Counting IDs preserves multiple additions even if messages share an ID; copying before broadcasting keeps the iteration safe if a listener appends a message.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnNewChatMessageReceived` | `FChatMessageDelegate(FChatMessage& Message)` | On a non-client call to `RegisterMessage`, after the item is appended and marked dirty; also from `OnRep_ChatMessages` for each message identified as newly added by replication. |
 `OnChatMessageChanged` | `FChatMessageDelegate(FChatMessage& Message)` | From `FMessageArrayContainer::PostReplicatedChange`, once per changed item, with a copy. |
 `OnChatMessageRemoved` | `FChatMessageDelegate(FChatMessage& Message)` | From `FMessageArrayContainer::PreReplicatedRemove`, before each removed item leaves the array, with a copy. |

## Lifecycle & Usage Notes

The handler's `PostInitProperties` establishes the container's non-replicated owner pointer, while `GetLifetimeReplicatedProps` enables replication of the container and the constructor makes the actor relevant to all clients. Use `RegisterMessage` through an authoritative game-side message flow; it is not an RPC and can append locally if called on a client. The handler's added-message notifications arrive locally when registering outside client mode and on clients through the replication notification path.

```cpp
// Call from the game's validated server-side message flow.
ChatHandler->RegisterMessage(FChatMessage(SenderName, MessageText));

const TArray<FChatMessage> History = ChatHandler->GetChatMessages();
```

## Related
* [Replicated Chat system](limen-online-chat-system-replicated-chat.md)
* [Replicated Chat Quick Start](limen-online-chat-quickstart-replicated-chat.md)
* [FChatMessage API](limen-online-chat-api-f-chat-message.md)
* [FMessageArrayContainer API](limen-online-chat-api-f-message-array-container.md)
* [ULimenChatBox API](limen-online-chat-api-u-limen-chat-box.md)