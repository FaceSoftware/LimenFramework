# UConfirmationModalAsyncAction

 | |
 :--- | :--- |
 **Module** | `LimenModals` |
 **Header** | `#include "Subsystems/LimenModalsSubsystem.h"` |
 **Inherits** | `UBlueprintAsyncActionBase` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`UConfirmationModalAsyncAction` exposes a confirmation modal as a Blueprint async node. It resolves a world from the Blueprint world-context object, requests a confirmation widget from that world's game-instance subsystem when activated, and forwards the widget's dismissal response through `OnModalDismissed`.

The node's completion delegate carries the modal widget but not the user's accepted/rejected value. The response is still received internally, but its boolean is not included in the confirmation node's broadcast. Use the consent async action when Blueprint needs the choice value.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnModalDismissed` | `FConfirmationModalDelegate` | Empty multicast delegate | `BlueprintAssignable` | Blueprint completion event. It broadcasts the dismissed modal widget; this action does not expose the accepted/rejected boolean. |

## Functions

### `DisplayConfirmationModal`

```cpp
static UConfirmationModalAsyncAction* DisplayConfirmationModal(const UObject* WorldContextObject, const FModalParams& InParams);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Modals", meta=(WorldContext="WorldContextObject"))`
* **Parameters:**
  * `WorldContextObject` — Object used by the engine to find the world for this action. If the engine or context cannot provide a world, the action retains a null world.
  * `InParams` — Title and body content to pass to the confirmation widget.
* **Returns:** A newly allocated async action. It is registered with the game instance only when both the resolved world and its game instance are valid.
* **Behavior:** Allocates the action, resolves the world using `GEngine->GetWorldFromContextObject` with `ReturnNull` behavior when `GEngine` exists, and stores the parameters. It registers with the game instance only when the world and game instance are present; it does not display the modal until activation.

### `Activate`

```cpp
virtual void Activate() override;
```
* **Specifiers:** C++ override; called by the Blueprint async-action lifecycle
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Does nothing if already activated or finished. Otherwise marks itself activated, calls the superclass, resolves the game instance and modal subsystem from its stored world, and requests a confirmation modal. If a valid widget is returned, it stores a weak reference and binds its response handler to `OnModalResponseReceived`. If no widget is available, it calls `SetReadyToDestroy()` without broadcasting completion.

### `SetReadyToDestroy`

```cpp
virtual void SetReadyToDestroy() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Marks the action finished, removes this action's response binding from the active modal if it is still valid, resets the weak modal reference, clears `OnModalDismissed`, nulls its world reference, and calls the superclass implementation.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnModalDismissed` (`FConfirmationModalDelegate`) | `void(ULimenGenericModalWidget* ModalWidget)` | Broadcast once after the bound widget reports a response. The handler copies the delegate, performs cleanup (which clears the stored delegate), then broadcasts the copy. The response's `bAccepted` value is intentionally not forwarded. |

## Lifecycle & Usage Notes

The async action retains the resolved world as a reflected object reference and keeps the active modal as a weak reference. `bActivated` prevents repeated activation, and `bFinished` prevents duplicate completion handling. On a response, the handler snapshots the event delegate before cleanup so listeners still receive that one completion even though cleanup clears the action's original delegate.

Bind the Blueprint completion pin before activation. A missing world, game instance, subsystem, configured class, or created widget causes cleanup without firing `OnModalDismissed`; the node has no separate failure event. The modal itself is not removed by this action. Its widget or another response handler must close it.

## Related
* [Parent System](limen-modals-system-modal-dialogs.md)
* [Quick Start](limen-modals-quickstart-modal-dialogs.md)