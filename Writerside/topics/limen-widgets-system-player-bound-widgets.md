# Player-Bound Widgets

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Entry Point** | `ULimenBaseHudWidget` (HUD), `ULimenMenuWidget` (menus) |
 **Dependencies** | `UMG`; `Engine` (`APlayerController`, `APawn`) |

## Overview & Problem Solved

HUD elements and menus usually need the local player controller and whichever pawn it currently possesses. The pawn can change after the widget is created (respawn, vehicle, spectator). These base classes take a controller, subscribe to `OnPossessedPawnChanged`, and forward changes through overridable events.

All of them inherit the [Widget Lifecycle](limen-widgets-system-widget-lifecycle.md) behavior. Binding is always explicit: call `BindPlayerController` yourself.

## Architecture & Key Components

```text
ULimenWidget
├── ULimenBaseHudWidget        (controller + pawn, Z 1)
└── ULimenMenuWidget           (controller, Z 10)
    └── ULimenGameMenuWidget   (+ pawn tracking)
        └── ULimenMenuWrapperWidget (+ one "initialized" event)
```

 Type | Role |
 :--- | :--- |
 [`ULimenBaseHudWidget`](limen-widgets-api-ulimen-base-hud-widget.md) | Abstract HUD base. Non-interactive by default and tracks the pawn. |
 [`ULimenMenuWidget`](limen-widgets-api-ulimen-menu-widget.md) | Abstract menu base. Sets the owning player and forwards it to nested menu widgets. |
 [`ULimenGameMenuWidget`](limen-widgets-api-ulimen-game-menu-widget.md) | Abstract menu base that also tracks the pawn. |
 [`ULimenMenuWrapperWidget`](limen-widgets-api-ulimen-menu-wrapper-widget.md) | Concrete game menu that raises `OnWidgetInitialized` once, after the first binding, and provides `ReturnToGame`. |

### Comparison

 | HUD | Menu | Game menu / wrapper |
 :--- | :--- | :--- | :--- |
 Default Z-order | `1` | `10` | `10` |
 Visible state | `HitTestInvisible` | `Visible` | `Visible` |
 Hidden state | `Collapsed` | `Collapsed` | `Collapsed` |
 Calls `SetOwningPlayer` | No | Yes | Yes |
 Forwards to nested menu widgets | No | Yes | Yes |
 Tracks pawn | Yes | No | Yes |
 Unbinds in `NativeDestruct` | Yes | Not applicable | **No** |

### Events

 Event | Declared on | C++ override point |
 :--- | :--- | :--- |
 `PlayerControllerBound(APlayerController*)` | HUD, Menu | `PlayerControllerBound_Implementation` (virtual) |
 `PawnBoundUpdated(APawn*)` | HUD, Game menu | `PawnBoundUpdated_Implementation` (virtual) |
 `OnWidgetInitialized()` | Wrapper | `OnWidgetInitialized_Implementation` (virtual) |

All three are `BlueprintNativeEvent`s. A Blueprint override must call the parent implementation if C++ logic has to run.

## Lifecycle & Data Flow

### HUD: `ULimenBaseHudWidget::BindPlayerController`

1. Removes the possession delegate from the previous controller.
2. Stores the new controller as a weak pointer.
3. Fires `PlayerControllerBound` (also with `nullptr`).
4. If the controller is valid, subscribes to `OnPossessedPawnChanged` and reads `GetPawn()`. Otherwise clears the pawn.
5. Fires `PawnBoundUpdated` with the pawn or `nullptr`.

Later possession changes update the weak pawn pointer and fire `PawnBoundUpdated` again. `NativeDestruct` removes the subscription and clears both pointers, so a HUD widget that was removed and re-added must be bound again.

### Menu: `ULimenMenuWidget::BindPlayerController`

1. Calls `SetOwningPlayer`.
2. Collects widgets with `WidgetTree->GetChildWidgets(this, ...)` and calls `BindPlayerController` on each `ULimenMenuWidget` found.
3. Stores `BoundPlayerController` (`BlueprintReadOnly`).
4. Fires `PlayerControllerBound`.

Nested menus therefore receive their event before the parent does.

<!-- TODO: verify nested propagation. GetChildWidgets is called with the user widget itself, which in the engine may only traverse named-slot content and not the widget's own WidgetTree root. -->

`GetBoundPlayerController<T>()` returns the controller through `CastChecked` with null allowed. A wrong `T` asserts.

### Game menu: `ULimenGameMenuWidget::BindPlayerController`

1. Removes the possession delegate from the previous controller.
2. Runs the menu binding above, **including `PlayerControllerBound`**.
3. Subscribes to `OnPossessedPawnChanged` and reads the current pawn.
4. Fires `PawnBoundUpdated`.

Inside `PlayerControllerBound`, `GetBoundPawn()` still returns the previous value (`nullptr` on the first bind). Read the pawn in `PawnBoundUpdated`.

### Wrapper: `ULimenMenuWrapperWidget`

The wrapper counts the `PlayerControllerBound` and `PawnBoundUpdated` calls and raises `OnWidgetInitialized` when the count reaches two. In practice this happens at the end of the first `BindPlayerController` call. The pawn can be `nullptr` at that moment, and so can the controller if you bound `nullptr`.

Counting stops at two, so later rebinds and possession changes never raise `OnWidgetInitialized` again on the same instance.

`ReturnToGame()` is a protected, `BlueprintCallable` virtual that:

1. Calls `HideWidget()`.
2. If `GetOwningPlayer()` is valid, sets `FInputModeGameOnly` and hides the mouse cursor.

The module has no matching "open" function. Set the UI input mode and cursor yourself when you show the menu.

## Decoupling & Extension Points

* The widgets depend only on `APlayerController` and `APawn`, not on a game-specific class.
* Override `PlayerControllerBound_Implementation` and `PawnBoundUpdated_Implementation` to resolve components from the controller or pawn.
* `BindPlayerController` is virtual on both hierarchies.
* Override `ReturnToGame` to add close behavior, such as unpausing. Call the parent to keep the hide and input-mode reset.

## Limitations & Edge Cases

<!-- BUG: ULimenMenuWrapperWidget::ReturnToGame ignores the HideWidget result, so input returns to the game while the menu stays visible if an animation is running. -->
* `ReturnToGame` does not check whether the hide started. If a show or hide animation is running, the input mode changes but `HideWidget` is refused.
* The wrapper counts calls, not distinct events. If an override of `PlayerControllerBound` or `PawnBoundUpdated` skips the parent call, `OnWidgetInitialized` waits until the other event has run twice. If both skip it, it never fires.
* `ULimenGameMenuWidget` stays subscribed to possession changes after it is removed from the viewport. It only unsubscribes when rebound. Call `BindPlayerController(nullptr)` to detach it.
* `ULimenGameMenuWidget` declares a private `BoundPlayerController` that hides the protected member of `ULimenMenuWidget`. C++ subclasses must use `GetBoundPlayerController()`.
* `ULimenMenuWidget::BindPlayerController` dereferences `WidgetTree` without a null check. Create menus with `CreateWidget`, not `NewObject`.
* The HUD class has no public pawn getter. Keep the value passed to `PawnBoundUpdated` if you need it later.
* Only local controllers have UI. Bind on the owning client.

## Related

* [Quick Start: Player-Bound Widgets](limen-widgets-quickstart-player-bound-widgets.md)
* [Widget Lifecycle](limen-widgets-system-widget-lifecycle.md)
* [Module Overview](limen-widgets-overview.md)
