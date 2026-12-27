# Input

 | |
 :--- | :--- |
 **Module** | `LimenCore` |
 **Entry Point** | `ULimenListenForKeyInput`, `ULimenGameViewportClient`, `ULimenWidgetInteractionComponent` |
 **Dependencies** | `LimenCore`, `Engine`, `InputCore`, `UMG`, `Slate`, `SlateCore`, `EnhancedInput` (only for the trigger type) |

## Overview & Problem Solved

This is a set of small, independent input helpers. They do not share state, and you can use any one of them without the others.

* **One-shot key wait** (`ULimenListenForKeyInput`): waits until a specific key is down on a given `APlayerController`, with a separate callback for "another key" and an optional timeout. Use it for "press X to continue" prompts and simple rebinding or tutorial checks. For gameplay actions, use Enhanced Input mappings instead.
* **Raw viewport input** (`ULimenGameViewportClient`): re-broadcasts key and character events that reach the game viewport. Use it for global observers such as text capture, "any input" detection or input-device detection.
* **World-space widget pointer** (`ULimenWidgetInteractionComponent`): the engine `UWidgetInteractionComponent` with auto-activation turned off.
* **Toggle trigger** (`ULimenInputTriggerToggle`): an empty placeholder class. It implements no toggle behavior.

## Architecture & Key Components

The key wait polls; the viewport client is event driven; the widget component is an engine subclass; the trigger is a stub.

 Type | Role |
 :--- | :--- |
 `ULimenListenForKeyInput` | `UBlueprintAsyncActionBase` that polls a player controller on every tick of its world. |
 `FListenForKeyInputDelegate` | Dynamic single-cast delegate with no parameters, used for all three outcomes. |
 `ULimenGameViewportClient` | `UGameViewportClient` subclass that exposes `OnKeyInput` and `OnCharInput`. |
 `FKeyInputEvent` / `FCharInputEvent` | Native (C++ only) multicast delegates carrying `const FInputKeyEventArgs&` and `const TCHAR`. |
 `ULimenWidgetInteractionComponent` | `UWidgetInteractionComponent` with `bAutoActivate = false`. |
 `ULimenInputTriggerToggle` | `UInputTrigger` subclass with no members and no overrides. |

All four classes are exported with `LIMENCORE_API`.

## Lifecycle & Data Flow

1. **Initialization:**
   * `ListenForKeyInput` resolves the world from the context object. It returns `nullptr` if there is no world, the controller is invalid, or the controller belongs to another world. Otherwise it creates the action (outer: the context object) and, if the world has a game instance, registers it with that game instance. The factory does **not** activate the action.
   * `Activate()` binds `FWorldDelegates::OnWorldTickStart` and `FWorldDelegates::OnWorldCleanup`. The timeout is enabled only when it is greater than zero. Repeated calls, or calls after completion, do nothing.
   * The viewport client is created by the engine only if the project names it in its configuration.
   * The widget interaction component stays inactive until you activate it or enable Auto Activate on the instance.
2. **Runtime Execution:**
   * Each tick of the listening world (ticks of other worlds are ignored), the key wait checks in this order:
     1. The controller is gone: finish without any callback.
     2. Subtract `DeltaTime` from the timeout. If it has elapsed, run `OnTimeout`.
     3. `IsInputKeyDown(Key)` is true: run `OnKeyPressed`.
     4. `IsInputKeyDown(EKeys::AnyKey)` is true: run `OnWrongKeyPressed`.
   * Completion unbinds both world delegates, then runs the callback, then calls `SetReadyToDestroy()`.
   * `InputKey` and `InputChar` call the parent first, then broadcast, and return the parent's result. The broadcast happens whether or not the parent handled the event.
   * The widget component's `Activate`, `Deactivate` and `PressPointerKey` overrides only call `Super`. All behavior is the engine's.
3. **Teardown:**
   * Cleanup of the listening world finishes the action without running any callback. `BeginDestroy` also removes both bindings.
   * The viewport delegates live as long as the viewport client, which normally outlives levels. Subscribers must remove their own bindings.

## Decoupling & Extension Points

* `ULimenListenForKeyInput::Activate`, `BeginDestroy` and the private `WorldTick` are virtual. The polling state is private, so a subclass cannot read or change the key or timeout.
* `ULimenGameViewportClient` can be subclassed. Call `Super::InputKey` and `Super::InputChar` to keep the broadcasts.
* The widget component can be subclassed like its engine parent.

## Limitations & Edge Cases

* **C++ callers must call `Activate()`.** The header comment says the factory creates and activates the action, but the implementation only creates it. In Blueprint, the async node calls `Activate` for you. <!-- TODO: verify which node(s) Blueprint exposes for ListenForKeyInput; the function has no BlueprintInternalUseOnly metadata. -->
* **Polling of held state, not press edges.** A key already held at activation completes on the first tick. A callback that immediately starts another wait will see the same key still down. <!-- TODO: verify whether a press and release inside a single frame can be missed by IsInputKeyDown. -->
* **Timeout wins ties.** If the timeout elapses on the same tick as the key press, only `OnTimeout` runs.
* **No cancel function.** There is no public way to abort a wait. Calling `SetReadyToDestroy()` does not remove the tick binding. To ignore a result, unbind or guard inside your own callback.
* **Silent endings.** Controller destruction and world cleanup run no callback.
* **No game instance.** Without one, nothing registers the action, so you must hold a strong reference until it completes.
* **Input is not consumed.** Other bindings still receive the key.
* **Pause.** The wait is driven by the world tick-start delegate, not by a timer. <!-- TODO: verify whether the timeout keeps counting while the game is paused. -->
* **Viewport client is exclusive.** A project has only one viewport client class. If you need another base (for example CommonUI's), you cannot also use this class without changing its parent. Analog axis events are not re-broadcast.
* **`ULimenInputTriggerToggle` does nothing.** Its `.cpp` contains only the include, so it inherits the base `UInputTrigger` state update. Do not assign it to a mapping expecting a toggle. <!-- TODO: verify the engine base UpdateState result (expected: ETriggerState::None, so the mapping never triggers). -->
* **Private module dependencies.** `UMG`, `InputCore`, `Slate` and `SlateCore` are private dependencies of `LimenCore`. Consumers that include the widget component or use `EKeys` must add them to their own `.Build.cs`.
* None of these helpers replicate. They act on local input only.

## Related

* [Quick Start: Input](limen-core-quickstart-input.md)
* [Module Overview](limen-core-module-overview.md)
