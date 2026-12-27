# Key Rebinding

 | |
 :--- | :--- |
 **Module** | `LimenKeyBindSettings` |
 **Entry Point** | `ULimenAsyncActionKeyRebind::RebindKey` |
 **Dependencies** | `Engine`, `EnhancedInput`, `InputCore`, `UMG`, `LimenCore`, `LimenModals`, `LimenWidgets`; `LimenGameFramework` (private) |

## Overview & Problem Solved

A rebind screen has to prompt the player, stop normal controller input, catch the next key, give up after a while, and put everything back. This system does that in one Blueprint-callable async action.

It only captures a key. It does not apply or save it, and it does not check for conflicts. Pass the result to the [key bindings](limen-key-bind-settings-system-key-bindings.md) system.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenAsyncActionKeyRebind`](limen-key-bind-settings-api-ulimen-async-action-key-rebind.md) | `UBlueprintAsyncActionBase` and `FTickableGameObject`. Runs the prompt, the timeout, and state restoration. |
 [`ALimenInputListener`](limen-key-bind-settings-api-alimen-input-listener.md) | Temporary actor derived from `ALimenGameplayManager`. Binds `EKeys::AnyKey`. It is declared without the API macro, so other modules cannot use it from C++. |
 `ALimenPlayerControllerBase` | Required controller type. Supplies `GetInputMode`, `SetInputMode`, and `SetUIInput`. |
 `ULimenModalsSubsystem` | Game instance subsystem that displays the timed modal. |
 `ULimenGenericModalWidget` | The prompt widget. |

| Delegate | Signature | When it fires |
| :--- | :--- | :--- |
| `OnKeyPressed` | `FOnKeyPressed(const FEnhancedActionKeyMapping& PressedKey)` | A key is pressed. The value is a copy of the input mapping with `Key` replaced. |
| `OnTimeout` | `FTimeoutDelegate()` | The elapsed time reaches the timeout. |

## Lifecycle & Data Flow

### Initialization

1. `RebindKey(WorldContext, PlayerController, KeyMapping, TimeoutTime)` creates the object and stores the arguments. Nothing else happens yet.
2. `Activate` resolves the world. A world context that cannot be resolved asserts.
3. If the controller is null, `Activate` returns. Neither delegate will fire.
4. It remembers the input mode, switches to `ELimenInputMode::Game`, and disables the controller's own input.
5. It displays a modal titled **Rebind Key** with the text **Press the new desired key. This will timeout in {0} seconds**.
6. It spawns the listener, enables its input, and starts ticking.

The Blueprint node calls `Activate` for you. C++ callers bind the delegates and then call it themselves.

### Runtime Execution

* The listener's key binding also runs while the game is paused.
* Each tick adds the delta time. The countdown text refreshes about once per second.
* **On a key press:** ticking stops, state is restored, `OnKeyPressed` is broadcast, and the action calls `SetReadyToDestroy()`.
* **On timeout:** ticking stops, state is restored, `OnTimeout` is broadcast, and the action calls `SetReadyToDestroy()`.

The overrides for the tick world, paused ticking, and editor ticking only forward to the `FTickableGameObject` defaults. The engine default for paused ticking is `false`, so the countdown stops while the game is paused.

### Teardown

State restoration destroys the listener, enables controller input, restores the previous input mode (or calls `SetUIInput()` if it was `Undefined`), and removes the modal. It uses `HideAndRemoveFromParent()` on completion and `RemoveFromParent()` during destruction.

Restoration happens before the result delegate is broadcast, so an input mode that your handler sets is kept. `BeginDestroy` restores state only if the listener still exists, as it does while an activated action is waiting. It also clears `OnKeyPressed`.

<!-- TODO: verify what DisplayTimedModal does with time on its own, and whether HideAndRemoveFromParent is animated -->

## Decoupling & Extension Points

* **Result handling:** The action knows nothing about settings. Your handler decides whether to accept, reject, or swap keys.
* **Timeout:** Passed per call.
* **Prompt:** The title and text are fixed, localized strings. The class has no virtual hook or property to replace the modal.

## Limitations & Edge Cases

* **Paused game:** A key press is captured while paused, but the timeout does not advance.
* **Listener removed early:** If something else destroys the listener, such as a world teardown, `BeginDestroy` no longer restores the controller or removes the modal.
* **Lifetime:** `RebindKey` does not call `RegisterWithGameInstance`. C++ callers must hold a strong reference, or garbage collection can end the rebind without any delegate.
* **No cancel:** There is no cancel function and no reserved cancel key. `Escape` is reported like any other key.
* **Other input:** Only the controller's own input is disabled. Mapping contexts stay applied.
* **One at a time:** Nothing stops two rebinds from running together. A second one remembers `Game` as the previous input mode. Guard against it in your UI.
* **Timeout values:** A timeout of zero or less expires on the first tick.
* **Missing subsystems:** The game instance, the modals subsystem, and the spawned listener are used without null checks.

## Related
* [Quick Start: Key Rebinding](limen-key-bind-settings-quickstart-key-rebinding.md)
* [Key Bindings](limen-key-bind-settings-system-key-bindings.md)
* [Module Overview](limen-key-bind-settings-overview.md)
