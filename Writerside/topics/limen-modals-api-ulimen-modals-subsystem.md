# ULimenModalsSubsystem

 | |
 :--- | :--- |
 **Module** | `LimenModals` |
 **Header** | `#include "Subsystems/LimenModalsSubsystem.h"` |
 **Inherits** | `UGameInstanceSubsystem` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenModalsSubsystem` is the C++ entry point for creating and displaying the confirmation, consent, and timed modal widgets configured in `ULimenModalsDeveloperSettings`. It is owned by a game instance and uses that subsystem's world to create the requested widget. The settings keep presentation classes out of gameplay callers: callers provide `FModalParams`, and the subsystem resolves the matching configured class.

The subsystem is not created in a dedicated-server process. Each display method synchronously loads its configured soft class, creates the widget, gives it the requested parameters, and calls `ShowWidget()`. The returned widget can be used to bind to its native response delegate; a missing/abstract class or an unusable world results in `nullptr` rather than a displayed modal.

## Properties

This class declares no public or protected properties.

## Functions

### `ShouldCreateSubsystem`

```cpp
virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
```
* **Specifiers:** C++ only
* **Parameters:**
  * `Outer` — The outer object supplied by the subsystem framework.
* **Returns:** `false` if the superclass rejects creation or the process is a dedicated server; otherwise `true`.
* **Behavior:** Calls the superclass implementation first and immediately returns `false` when it does not permit creation. If permitted, it excludes dedicated-server processes by checking `IsRunningDedicatedServer()`.

### `DisplayConfirmationModal`

```cpp
ULimenGenericModalWidget* DisplayConfirmationModal(const FModalParams& InParams);
```
* **Specifiers:** C++ only
* **Parameters:**
  * `InParams` — Title and body content to assign to the configured confirmation widget.
* **Returns:** The created and shown widget, or `nullptr` when its configured class or world cannot be used.
* **Behavior:** Gets the default `ULimenModalsDeveloperSettings`, synchronously loads `ConfirmationModalClass`, then delegates widget creation and initialization to the internal display path. The settings lookup is guarded by `check`, so a missing settings object is an assertion failure rather than a recoverable null result.

### `DisplayConsentModal`

```cpp
ULimenGenericModalWidget* DisplayConsentModal(const FModalParams& InParams);
```
* **Specifiers:** C++ only
* **Parameters:**
  * `InParams` — Title and body content to assign to the configured consent widget.
* **Returns:** The created and shown widget, or `nullptr` when its configured class or world cannot be used.
* **Behavior:** Gets the default settings object, synchronously loads `ConsentModalClass`, then uses the shared display path to initialize and show the widget. The settings lookup is guarded by `check`.

### `DisplayTimedModal`

```cpp
ULimenGenericModalWidget* DisplayTimedModal(const FModalParams& InParams);
```
* **Specifiers:** C++ only
* **Parameters:**
  * `InParams` — Title and body content to assign to the configured timed widget.
* **Returns:** The created and shown widget, or `nullptr` when its configured class or world cannot be used.
* **Behavior:** Gets the default settings object, synchronously loads `TimedModalClass`, then uses the shared display path to initialize and show the widget. The settings lookup is guarded by `check`.

## Lifecycle & Usage Notes

The engine creates this subsystem with its owning game instance. Because creation is disabled for dedicated servers, callers should still handle the possibility that `GetSubsystem<ULimenModalsSubsystem>()` returns `nullptr` in worlds where no subsystem was created. A configured soft class is loaded synchronously on the display request, so the first request can perform a synchronous asset load.

The shared display path returns `nullptr` if the class is unset, abstract, or if the subsystem's world is invalid or has no game instance. It also checks the result of `CreateWidget`; on success it calls `SetParams(InParams)`, then `ShowWidget()`, and returns the instance. The subsystem does not itself close the modal when a response arrives; the widget or its response handler must remove it.

## Related
* [Parent System](limen-modals-system-modal-dialogs.md)
* [Quick Start](limen-modals-quickstart-modal-dialogs.md)