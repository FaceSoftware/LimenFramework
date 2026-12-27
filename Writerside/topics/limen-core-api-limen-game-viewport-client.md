# ULimenGameViewportClient

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Subsystems/LimenGameViewportClient.h"` |
| **Inherits** | `UGameViewportClient` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenGameViewportClient` republishes raw viewport key and character input through native multicast delegates. It leaves the engine's input handling intact: each override calls its parent first, broadcasts the received event, and returns the parent's handled result. Use it when native systems need viewport-wide input notifications rather than only input routed through a particular actor or widget.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnCharInput` | `FCharInputEvent` | No listeners | Native multicast delegate member | Broadcasts the character from each `InputChar` call. |
| `OnKeyInput` | `FKeyInputEvent` | No listeners | Native multicast delegate member | Broadcasts the `FInputKeyEventArgs` from each `InputKey` call. |

## Functions

### `InputKey`
```cpp
virtual bool InputKey(const FInputKeyEventArgs& EventArgs) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `EventArgs` — key event received by the game viewport.
* **Returns:** The result from `UGameViewportClient::InputKey`.
* **Behavior:** Calls the parent implementation, broadcasts `EventArgs` on `OnKeyInput` regardless of the parent result, then returns that result.

### `InputChar`
```cpp
virtual bool InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Character) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `InViewport` and `ControllerId` are forwarded to the parent; `Character` is the character input to broadcast.
* **Returns:** The result from `UGameViewportClient::InputChar`.
* **Behavior:** Calls the parent implementation, broadcasts `Character` on `OnCharInput` regardless of the parent result, then returns that result.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnKeyInput` | `FKeyInputEvent(const FInputKeyEventArgs&)` | After the parent `InputKey` handler runs, for each key event received. |
| `OnCharInput` | `FCharInputEvent(const TCHAR)` | After the parent `InputChar` handler runs, for each character received. |

## Lifecycle & Usage Notes

These are native (non-dynamic) multicast delegates, so listeners bind in C++ and must remove their bindings according to their own lifetime. This class must be selected as the project's game viewport client for the overrides to receive viewport input; merely creating an instance does not install it as the active viewport client.

## Related
* [Input System](limen-core-system-input.md)
* [Quick Start](limen-core-quickstart-input.md)