# Modal Dialogs

 | |
 :--- | :--- |
 **Module** | `LimenModals` |
 **Entry Point** | `ULimenModalsSubsystem` (C++), `UConfirmationModalAsyncAction` / `UConsentModalAsyncAction` (Blueprint) |
 **Dependencies** | `Core`, `CoreUObject`, `Engine`, `DeveloperSettings`, `UMG`, `Slate`, `SlateCore`, `LimenWidgets` |

## Overview & Problem Solved

A modal dialog needs the same steps every time: choose a widget class, create it, pass it the texts, show it, wait for an answer and hide it. This system centralizes those steps. Callers never name a widget class. They ask for a **kind** of modal, and the project decides in its settings which widget implements it.

 Kind | Settings property | C++ request | Blueprint node |
 :--- | :--- | :--- | :--- |
 Confirmation | `ConfirmationModalClass` | `DisplayConfirmationModal` | Yes. Reports dismissal only. |
 Consent | `ConsentModalClass` | `DisplayConsentModal` | Yes. Reports dismissal and `bAccepted`. |
 Timed | `TimedModalClass` | `DisplayTimedModal` | No |

The three C++ requests run the same code and differ only in the settings property they read. The meaning of each kind (one button or two, a countdown) comes entirely from the widget you write.

Use this system for dialogs that ask for one answer. It does not queue requests, track open modals, change the input mode or pause the game.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenModalsSubsystem`](limen-modals-api-ulimen-modals-subsystem.md) | Loads the configured class, creates the widget, passes the parameters and shows it. Keeps no state. |
 [`ULimenModalsDeveloperSettings`](limen-modals-api-ulimen-modals-developer-settings.md) | Holds one `TSoftClassPtr<ULimenGenericModalWidget>` per kind. |
 [`ULimenGenericModalWidget`](limen-modals-api-ulimen-generic-modal-widget.md) | Abstract view base. Stores `FModalParams`, fires the update hooks, broadcasts the response and hides itself. |
 [`FModalParams`](limen-modals-api-fmodal-params.md) | `Title` and `Content` as `FText`. |
 [`UConfirmationModalAsyncAction`](limen-modals-api-uconfirmation-modal-async-action.md) | One-shot Blueprint wrapper around `DisplayConfirmationModal`. |
 [`UConsentModalAsyncAction`](limen-modals-api-uconsent-modal-async-action.md) | One-shot Blueprint wrapper around `DisplayConsentModal`. |

The boundaries are:

* **Caller to view:** callers hold only a `ULimenGenericModalWidget*` and its response delegate.
* **View selection:** soft class references in the settings, so a project can swap widgets without code changes at the call sites.
* **Layout:** the module defines no widget tree, buttons or styling.
* **Presentation:** showing and hiding use `ShowWidget` and `HideWidget` from `ULimenWidget` in the `LimenWidgets` module.

### Request Parameters

 Field | Type | Default |
 :--- | :--- | :--- |
 `Title` | `FText` | Culture-invariant `ModalTitle` |
 `Content` | `FText` | Culture-invariant `ModalContent` |

`FModalParams` has a default constructor, a `const FString&` pair constructor that converts with `FText::FromString`, and a `const FText&` pair constructor. Use the `FText` form for localized text. Both properties are `EditAnywhere, BlueprintReadWrite`.

### Widget Defaults

The `ULimenGenericModalWidget` constructor configures the `ULimenWidget` base as follows.

 Call | Value |
 :--- | :--- |
 `SetWidgetLevel` | `20` |
 `SetDefaultVisibleState` | `ESlateVisibility::Visible` |
 `SetDefaultHiddenState` | `ESlateVisibility::Collapsed` |
 `SetVisibilityInternal` | The default visible state |

<!-- TODO: verify what ULimenWidget does with the widget level (assumed to be layering order), and what ShowWidget and HideWidget do (viewport attachment, removal, animation, owning references); LimenWidgets is outside this module -->

## Lifecycle & Data Flow

### Initialization

The module's `StartupModule` and `ShutdownModule` are empty. The engine creates `ULimenModalsSubsystem` with each game instance. `ShouldCreateSubsystem` returns `false` if the parent implementation does, or if `IsRunningDedicatedServer()` is true. The subsystem does not override `Initialize` or `Deinitialize`.

### Displaying a Modal

1. A caller invokes `DisplayConfirmationModal`, `DisplayConsentModal` or `DisplayTimedModal`.
2. The subsystem reads the settings class default object and calls `LoadSynchronous()` on the matching soft class. A class that is not yet loaded can cause a load hitch.
3. `DisplayModalInternal` returns `nullptr` if any of these is true:
   * the class is null (unset or failed to load);
   * the class is flagged `CLASS_Abstract`;
   * the game instance's world is not valid;
   * the world has no game instance.
4. It calls `CreateWidget<ULimenGenericModalWidget>(World, ModalClass)` and returns `nullptr` if that fails. No owning player is passed.
5. It calls `SetParams`, which:
   1. copies the parameters into `ModalParams`;
   2. calls the C++ virtual `ModalParamsUpdated`;
   3. fires the Blueprint event **Modal Params Updated** (`K2_ModalParamsUpdated`).
6. It calls `ShowWidget()` and returns the widget.

No step writes a log message on failure, so check the returned pointer.

Because `SetParams` runs before `ShowWidget`, the parameters are available before the widget is shown. Do not count on `NativeConstruct` having run when the update hooks fire, and do not overwrite the texts there.

### Receiving a Response

1. The widget subclass calls the protected `ModalDismissed(bAccepted)`, from C++ or from its Blueprint graph.
2. `ModalDismissed` broadcasts `OnModalResponseReceived(this, bAccepted)` while the widget is still displayed.
3. It then calls `HideWidget()`.

Listeners therefore run before the widget is hidden. Do not show or reuse the same widget instance from a response listener, because the following `HideWidget()` call hides it again. Request a new modal instead.

`ModalDismissed` has no once-only guard. Every call broadcasts again.

 Delegate | Signature | When it fires |
 :--- | :--- | :--- |
 `OnModalResponseReceived` | Native multicast: `(ULimenGenericModalWidget* ModalWidget, bool bAccepted)` | Every call to `ModalDismissed`. |
 `UConfirmationModalAsyncAction::OnModalDismissed` | Dynamic multicast: `(ULimenGenericModalWidget* ModalWidget)` | First response from the action's modal. |
 `UConsentModalAsyncAction::OnModalDismissed` | Dynamic multicast: `(ULimenGenericModalWidget* ModalWidget, bool bAccepted)` | First response from the action's modal. |

### Async Action Flow

Both async actions follow the same sequence.

1. **Factory** (`DisplayConfirmationModal` / `DisplayConsentModal`): creates the action, resolves the world from the context object (null on failure) and copies the parameters. It registers the action with the game instance only when both the world and the game instance exist.
2. **`Activate`**: does nothing if already activated or finished. Otherwise it finds the subsystem, requests the modal and binds to `OnModalResponseReceived`.
3. **Failure**: if no widget is returned (no world, no subsystem, no configured class and so on), the action calls `SetReadyToDestroy`. `OnModalDismissed` **never fires**, and there is no failure pin.
4. **Response**: the action copies its delegate, calls `SetReadyToDestroy` and broadcasts the copy. Each action therefore reports at most once. The confirmation action discards `bAccepted`.

### Teardown

`SetReadyToDestroy` marks the action finished, removes its binding from the widget if the widget still exists, clears the weak widget pointer, clears `OnModalDismissed`, drops the world reference and releases the action's lifetime. It does not close the modal.

The subsystem holds no reference to the widgets it creates, and the async actions hold only a weak pointer. A widget's lifetime depends on how it is shown and on any references you keep.

## Decoupling & Extension Points

 Extension point | How to use it |
 :--- | :--- |
 Settings soft classes | Assign your own widget class per modal kind. |
 `ModalParamsUpdated(const FModalParams&)` | C++ virtual with an empty default. Override it to push the texts into your controls. |
 **Modal Params Updated** | `BlueprintImplementableEvent` with the same purpose for Widget Blueprints. It fires after the C++ virtual. |
 `ModalParams` | Protected, `BlueprintReadOnly` copy of the last parameters. |
 `ModalDismissed(bool)` | Protected, `BlueprintCallable` method that your subclass calls to answer. |
 `OnModalResponseReceived` | Subscribe from C++ to react to the answer. It is not a Blueprint delegate. |
 `SetParams(const FModalParams&)` | Public C++ method, so you can create a modal widget yourself and initialize it without the subsystem. |

A Widget Blueprint can be parented directly to `ULimenGenericModalWidget`; no intermediate C++ class is required. The module defines no interfaces or Gameplay Tags.

## Limitations & Edge Cases

* **No timer:** `DisplayTimedModal` has no duration or countdown. The widget configured in `TimedModalClass` must implement the timeout, and cancel it when the user answers first.
* **No timed Blueprint node**, and the subsystem's display methods are not `BlueprintCallable`.
* **Early responses are lost:** callers and async actions bind after the display call returns. A response sent from inside an update hook or during `ShowWidget` reaches none of them. If it is sent from an update hook, the `ShowWidget` call that follows runs after the widget's `HideWidget`.
* **Unanswered async actions persist:** if a modal is closed without calling `ModalDismissed` (for example by your own code or a level change), its action is not finished and stays registered with the game instance.
* **No stacking policy:** each request creates a new widget, and all modals use the same widget level.
* **No input handling:** set the input mode, cursor and focus yourself.
* **Local only:** nothing is replicated. In multiplayer, request modals on the owning client.
* **Dedicated servers:** `GetSubsystem<ULimenModalsSubsystem>()` returns `nullptr` in a dedicated server process.
* **Game thread:** the system creates UMG widgets, so call it from the game thread.
* **Split screen:** a request cannot target a particular local player.

## Related

* [Quick Start: Modal Dialogs](limen-modals-quickstart-modal-dialogs.md)
* [Module Overview](limen-modals-overview.md)
