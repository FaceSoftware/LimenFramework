# ULimenChatBox

 | |
 :--- | :--- |
 **Module** | `LimenOnlineChat` |
 **Header** | `#include "UMG/LimenChatBox.h"` |
 **Inherits** | `ULimenMenuWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenChatBox` is a menu-widget base that adapts the native new-message event from [`ALimenChatHandler`](limen-online-chat-api-a-limen-chat-handler.md) into the Blueprint-implementable `MessageReceived` event. Binding also replays the handler's current history in oldest-first order, so a widget can display messages that arrived before it was bound.

The header explicitly marks the class as work in progress. This class does not define a visual layout, input controls, or separate change/removal handling; a Blueprint subclass is expected to implement the message presentation.

## Functions

### `BindChatHandler`

```cpp
void BindChatHandler(ALimenChatHandler* Handler);
```
* **Specifiers:** C++ only; not a `UFUNCTION`
* **Parameters:**
  * `Handler` — Chat handler to observe. Invalid or null objects are ignored.
* **Returns:** Nothing.
* **Behavior:** For a valid handler, removes existing bindings owned by this widget from that handler's `OnNewChatMessageReceived` delegate, then adds a weak lambda that calls `MessageReceived` for each new message. It then obtains `GetChatMessages()` and calls `MessageReceived` for each existing message in the returned oldest-first order. If the history is empty, it returns after installing the delegate binding. The weak binding does not keep the widget alive.

### `MessageReceived`

```cpp
void MessageReceived(const FChatMessage& NewMessage);
```
* **Specifiers:** `UFUNCTION(BlueprintImplementableEvent)`; protected
* **Parameters:**
  * `NewMessage` — Existing or newly received chat message to present.
* **Returns:** Nothing.
* **Behavior:** Blueprint implements this event to render or otherwise handle a message. The C++ widget invokes it while replaying history during binding and from the delegate lambda for subsequent new messages.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `MessageReceived` | `void(const FChatMessage& NewMessage)` | Called once per existing history item when a valid handler is bound, then for each subsequent `OnNewChatMessageReceived` notification from that handler. |

## Lifecycle & Usage Notes

Bind after both the widget and handler are valid. Passing an invalid handler does nothing and does not replay history. Rebinding the same widget to the same handler first removes its existing bindings there, avoiding duplicate delivery from that source. Binding to a different handler does not remove a prior binding from the previous handler; retain that behavior in mind if switching sources while the widget remains alive. The class provides no explicit unbind method and does not subscribe to changed or removed notifications.

<!-- BUG: Binding this widget to a different handler leaves its delegate binding on the previous handler active. -->

```cpp
if (IsValid(ChatBox) && IsValid(ChatHandler))
{
    ChatBox->BindChatHandler(ChatHandler);
}
```

## Related
* [Replicated Chat system](limen-online-chat-system-replicated-chat.md)
* [Replicated Chat Quick Start](limen-online-chat-quickstart-replicated-chat.md)
* [ALimenChatHandler API](limen-online-chat-api-a-limen-chat-handler.md)
* [FChatMessage API](limen-online-chat-api-f-chat-message.md)