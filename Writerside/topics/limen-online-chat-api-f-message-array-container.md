# FMessageArrayContainer

 | |
 :--- | :--- |
 **Module** | `LimenOnlineChat` |
 **Header** | `#include "Actors/LimenChatHandler.h"` |
 **Inherits** | `FFastArraySerializer` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FMessageArrayContainer` is the Fast Array serializer that stores the chat history replicated by [`ALimenChatHandler`](limen-online-chat-api-a-limen-chat-handler.md). Its `Items` array contains [`FChatMessage`](limen-online-chat-api-f-chat-message.md) entries. Fast Array callbacks translate replication additions, changes, and removals into notifications on the owning handler; added IDs are buffered until the handler's `OnRep_ChatMessages` processes them.

The container is a serializer and notification bridge, not an independent chat service. Its `Owner` back-reference is assigned by the handler after property initialization and is not replicated. `TStructOpsTypeTraits` enables the custom delta serializer for this struct.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Items` | `TArray<FChatMessage>` | Empty | `UPROPERTY()` | Fast Array entries representing the chat history. |
 `Owner` | `ALimenChatHandler*` | `nullptr` | C++ member; not replicated | Handler that receives change/removal notifications. The actor assigns this pointer in `PostInitProperties`. |
 `PendingAddedIds` | `TArray<FGuid>` | Empty | C++ member; not replicated | IDs captured by `PostReplicatedAdd` and consumed/reset by `OnRep_ChatMessages` to identify newly replicated entries. |

## Functions

### `PreReplicatedRemove`

```cpp
void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);
```
* **Specifiers:** Fast Array replication callback; C++ only
* **Parameters:**
  * `RemovedIndices` — Indices of entries being removed from `Items`.
  * `FinalSize` — Array size after the replication update; the implementation does not read it.
* **Returns:** Nothing.
* **Behavior:** If `Owner` is null, returns without notification. Otherwise, copies each indexed message and broadcasts it through `Owner->OnChatMessageRemoved` before removal. Listeners receive a copy, so the callback can observe the message that is about to disappear.

### `PostReplicatedAdd`

```cpp
void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
```
* **Specifiers:** Fast Array replication callback; C++ only
* **Parameters:**
  * `AddedIndices` — Indices of entries added to `Items`.
  * `FinalSize` — Array size after the replication update; the implementation does not read it.
* **Returns:** Nothing.
* **Behavior:** Appends each added entry's `Id` to `PendingAddedIds`. It does not broadcast immediately; `ALimenChatHandler::OnRep_ChatMessages` matches these IDs to the current entries, orders the added messages, and broadcasts `OnNewChatMessageReceived`.

### `PostReplicatedChange`

```cpp
void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);
```
* **Specifiers:** Fast Array replication callback; C++ only
* **Parameters:**
  * `ChangedIndices` — Indices of entries changed by replication.
  * `FinalSize` — Array size after the replication update; the implementation does not read it.
* **Returns:** Nothing.
* **Behavior:** If `Owner` is null, returns without notification. Otherwise, copies each changed entry and broadcasts it through `Owner->OnChatMessageChanged`.

### `NetDeltaSerialize`

```cpp
bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParams);
```
* **Specifiers:** C++ only; selected by `WithNetDeltaSerializer = true`
* **Parameters:**
  * `DeltaParams` — Unreal Fast Array delta-serialization state.
* **Returns:** The result of `FFastArraySerializer::FastArrayDeltaSerialize`.
* **Behavior:** Serializes `Items` as a delta using this container as the owning serializer.

## Delegates & Events

The container does not declare delegates. Its replication callbacks forward messages to the handler's `OnChatMessageRemoved` and `OnChatMessageChanged`; newly added IDs are deferred for the handler's `OnNewChatMessageReceived` broadcast.

## Lifecycle & Usage Notes

The owning actor sets `Owner` in `PostInitProperties`, after UObject property initialization because archetype copying may replace the container. `RegisterMessage` marks an appended item dirty so Fast Array replication can transmit it. The callbacks use the supplied indices to access `Items`; their indices are expected to be valid for the replication callback being processed.

Normal game code should add and query messages through the handler rather than manually manipulating this serializer's public fields.

## Related
* [Replicated Chat system](limen-online-chat-system-replicated-chat.md)
* [Replicated Chat Quick Start](limen-online-chat-quickstart-replicated-chat.md)
* [FChatMessage API](limen-online-chat-api-f-chat-message.md)
* [ALimenChatHandler API](limen-online-chat-api-a-limen-chat-handler.md)