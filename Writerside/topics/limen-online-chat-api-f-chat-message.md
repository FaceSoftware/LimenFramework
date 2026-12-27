# FChatMessage

 | |
 :--- | :--- |
 **Module** | `LimenOnlineChat` |
 **Header** | `#include "Actors/LimenChatHandler.h"` |
 **Inherits** | `FFastArraySerializerItem` |
 **Reflection** | `USTRUCT(Blueprintable)` |

## Purpose & Role

`FChatMessage` is one item in the replicated chat history owned by [`ALimenChatHandler`](limen-online-chat-api-a-limen-chat-handler.md). It carries a sender display name, message text, creation timestamp, and GUID. The containing [`FMessageArrayContainer`](limen-online-chat-api-f-message-array-container.md) uses it as a Fast Array item, allowing Unreal replication to report item additions, changes, and removals.

Constructing a message with sender and content captures `FDateTime::Now()` and creates a new GUID. This type does not itself send, validate, encrypt, or display text. Its three per-item replication delegates are deprecated in favor of the handler-level events.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnPreReplicatedRemove` | `FReplicationEvent` | Unbound | C++ member | Legacy callback invoked by `PreReplicatedRemove` just before the item is removed. Deprecated; use `ALimenChatHandler::OnChatMessageRemoved`. |
 `OnPostReplicatedAdd` | `FReplicationEvent` | Unbound | C++ member | Legacy callback invoked by `PostReplicatedAdd` after the item is added. Deprecated; use `ALimenChatHandler::OnNewChatMessageReceived`. |
 `OnPostReplicatedChange` | `FReplicationEvent` | Unbound | C++ member | Legacy callback invoked by `PostReplicatedChange` after the item changes. Deprecated; use `ALimenChatHandler::OnChatMessageChanged`. |
 `SenderName` | `FString` | Empty | `UPROPERTY(BlueprintReadOnly)` | Display name stored with the message. |
 `MessageContent` | `FString` | Empty | `UPROPERTY(BlueprintReadOnly)` | Text stored in the message. |
 `Timestamp` | `FDateTime` | Default-constructed | `UPROPERTY(BlueprintReadOnly)` | Local date/time assigned by the two-argument constructor; the default constructor leaves it default-constructed. |
 `Id` | `FGuid` | Default-constructed | `UPROPERTY(BlueprintReadOnly)` | Message identifier. The two-argument constructor assigns a newly generated GUID. |

`FReplicationEvent` is a single-cast delegate taking `const FFastArraySerializer&`.

## Functions

### `FChatMessage`

```cpp
FChatMessage();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** A default-constructed message.
* **Behavior:** Leaves the fields at their default-constructed values and binds no replication callbacks.

### `FChatMessage`

```cpp
explicit FChatMessage(const FString& InSenderName, const FString& InMessageContent);
```
* **Specifiers:** C++ `explicit` constructor
* **Parameters:**
  * `InSenderName` — Sender display name copied into `SenderName`.
  * `InMessageContent` — Message text copied into `MessageContent`.
* **Returns:** A message initialized with the supplied sender and text.
* **Behavior:** Sets `Timestamp` to the current local time and `Id` to `FGuid::NewGuid()`; it performs no validation or sanitization.

### `PreReplicatedRemove`

```cpp
void PreReplicatedRemove(const FFastArraySerializer& InArraySerializer);
```
* **Specifiers:** Fast Array replication callback; C++ only
* **Parameters:**
  * `InArraySerializer` — Serializer associated with the replicated array.
* **Returns:** Nothing.
* **Behavior:** Calls `OnPreReplicatedRemove.ExecuteIfBound(InArraySerializer)` immediately before removal. The returned bound-state value is ignored. Prefer the owning handler's `OnChatMessageRemoved` event.

### `PostReplicatedAdd`

```cpp
void PostReplicatedAdd(const FFastArraySerializer& InArraySerializer);
```
* **Specifiers:** Fast Array replication callback; C++ only
* **Parameters:**
  * `InArraySerializer` — Serializer associated with the replicated array.
* **Returns:** Nothing.
* **Behavior:** Calls `OnPostReplicatedAdd.ExecuteIfBound(InArraySerializer)` after addition and ignores the returned bound-state value. Prefer `ALimenChatHandler::OnNewChatMessageReceived`.

### `PostReplicatedChange`

```cpp
void PostReplicatedChange(const FFastArraySerializer& InArraySerializer);
```
* **Specifiers:** Fast Array replication callback; C++ only
* **Parameters:**
  * `InArraySerializer` — Serializer associated with the replicated array.
* **Returns:** Nothing.
* **Behavior:** Calls `OnPostReplicatedChange.ExecuteIfBound(InArraySerializer)` after change and ignores the returned bound-state value. Prefer `ALimenChatHandler::OnChatMessageChanged`.

## Lifecycle & Usage Notes

The two-argument constructor generates the timestamp and ID at the point where that message instance is created. Fast Array replication invokes the item callbacks on replicated changes; the handler's container callbacks provide the preferred centralized notifications. The message fields are Blueprint-readable but have no Blueprint write specifier.

```cpp
FChatMessage Message(TEXT("Player"), TEXT("Hello"));
// Register through the handler so the item is added to and marked dirty in its replicated history.
ChatHandler->RegisterMessage(Message);
```

## Related
* [Replicated Chat system](limen-online-chat-system-replicated-chat.md)
* [Replicated Chat Quick Start](limen-online-chat-quickstart-replicated-chat.md)
* [ALimenChatHandler API](limen-online-chat-api-a-limen-chat-handler.md)
* [FMessageArrayContainer API](limen-online-chat-api-f-message-array-container.md)