# FLimenOnlineChatModule

 | |
 :--- | :--- |
 **Module** | `LimenOnlineChat` |
 **Header** | `#include "LimenOnlineChat.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenOnlineChatModule` is the Unreal module interface implementation registered for the `LimenOnlineChat` module. Unreal invokes its startup and shutdown hooks as the module is loaded and unloaded. The implementation currently leaves both hooks empty, so this module entry point performs no registration or other work; chat behavior lives in the handler, message container, settings, and widget types.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override; not a `UFUNCTION`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation body is empty. Loading the module does not register additional services or initialize chat state through this method.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override; not a `UFUNCTION`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation body is empty; it performs no module-specific teardown.

## Lifecycle & Usage Notes

`IMPLEMENT_MODULE(FLimenOnlineChatModule, LimenOnlineChat)` registers this class as the module's entry point. Unreal owns the module lifecycle and calls the overrides; game code does not instantiate this class to access the chat API. The class declares no properties, delegates, or additional lifecycle-managed objects.

## Related
* [Replicated Chat system](limen-online-chat-system-replicated-chat.md)
* [Replicated Chat Quick Start](limen-online-chat-quickstart-replicated-chat.md)
* [ALimenChatHandler API](limen-online-chat-api-a-limen-chat-handler.md)
* [ULimenOnlineDeveloperSettings API](limen-online-chat-api-u-limen-online-developer-settings.md)