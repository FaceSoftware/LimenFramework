# UConsentModalAsyncAction

 | |
 :--- | :--- |
 **Module** | `LimenModals` |
 **Header** | `#include "Subsystems/LimenModalsSubsystem.h"` |
 **Inherits** | `UBlueprintAsyncActionBase` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`UConsentModalAsyncAction` provides a Blueprint async node for displaying the configured consent modal and receiving the user's decision. It resolves a world from the supplied Blueprint world-context object, requests the modal from the world’s `ULimenModalsSubsystem` when activated, and reports the response through a completion delegate.

Unlike the confirmation async action, this node includes the accepted/rejected boolean in its completion event. It does not own the widget's visual dismissal behavior; receiving a response completes the async action, while the widget or response listener remains responsible for removing the modal.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnModalDismissed` | `FConsentModalDelegate` | Empty multicast delegate | `BlueprintAssignable` | Blueprint completion event carrying both the dismissed modal widget and the user's accepted/rejected result. |

## Functions

### `DisplayConsentModal`

```cpp
static UConsentModalAsyncAction* DisplayConsentModal(const UObject* WorldContextObject, const FModalParams& InParams);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Modals", meta=(WorldContext="WorldContextObject"))`
* **Parameters:**
  * `WorldContextObject` — Object used by the engine to find the world for this action. If the engine or context cannot provide a world, the action retains a null world.
  * `InParams` — Title and body content to pass to the consent widget.
* **Returns:** A newly allocated async action. It is registered with the game instance only when both the resolved world and its game instance are valid.
* **Behavior:** Allocates the action, resolves its world using `GEngine->GetWorldFromContextObject` with `ReturnNull` behavior when `GEngine` exists, and stores the parameters. It registers with the game instance only when the world and game instance are present; the modal is created later by `Activate()`.

### `Activate`

```cpp
virtual void Activate() override;
```
* **Specifiers:** C++ override; called by the Blueprint async-action lifecycle
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Does nothing if already activated or finished. Otherwise marks itself activated, calls the superclass, gets the game instance and modal subsystem from its stored world, and requests a consent modal. For a valid returned widget, it stores a weak reference and binds the response handler. If no valid widget is returned, it calls `SetReadyToDestroy()` without broadcasting completion.

### `SetReadyToDestroy`

```cpp
virtual void SetReadyToDestroy() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Marks the action finished, removes this action's response binding from the active modal if it is valid, resets the weak modal reference, clears `OnModalDismissed`, nulls its world reference, and calls the superclass implementation.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnModalDismissed` (`FConsentModalDelegate`) | `void(ULimenGenericModalWidget* ModalWidget, bool bAccepted)` | Broadcast once after the bound widget reports a response. The handler snapshots the delegate, cleans up (clearing the stored delegate), and broadcasts the snapshot with the widget and original response boolean. |

## Lifecycle & Usage Notes

The action holds the world through a reflected object pointer and tracks the displayed widget weakly. Its activation and completion flags prevent a second display attempt and duplicate response handling. On response, the handler copies `OnModalDismissed` before calling `SetReadyToDestroy()`, so the cleanup's delegate clear does not suppress the current notification.

Bind the Blueprint completion pin before activation. If world resolution, game-instance lookup, subsystem lookup, class loading, or widget creation fails, the action cleans itself up without firing its completion delegate; there is no separate failure event. The action does not remove the modal widget after its response.

## Related
* [Parent System](limen-modals-system-modal-dialogs.md)
* [Quick Start](limen-modals-quickstart-modal-dialogs.md)