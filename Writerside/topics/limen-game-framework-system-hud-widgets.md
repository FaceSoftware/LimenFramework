# HUD Widgets

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Entry Point** | `ALimenBaseHUD` |
 **Dependencies** | `Engine`, `UMG`, `LimenWidgets` |

## Overview & Problem Solved

`ALimenBaseHUD` gives a project one place to create, track, show, hide and destroy its widgets. Subclasses create widgets in `InitializeWidgets`, release them in `DestroyWidgets`, and can generate per-widget accessors with `DECLARE_WIDGET_ACCESSORS`. The player controller builds the HUD's widgets when the HUD is created and rebuilds them when the pawn or player state changes.

The class is declared `Abstract`, so you must subclass it. `ALimenGameModeBase` still assigns it as the default `HUDClass`, which cannot be spawned until you override it.

<!-- BUG: ALimenGameModeBase sets HUDClass to ALimenBaseHUD, which is declared Abstract and cannot be spawned -->

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenBaseHUD`](limen-game-framework-api-limen-base-hud.md) | Abstract widget factory, tracker and visibility gate. |
 `ULimenWidget` | Base widget type with `ShowWidget`, `HideWidget` and `IsShowing` (`LimenWidgets`). |
 `ULimenBaseHudWidget` | Required base for `CreateHudWidget`; receives `BindPlayerController`. |
 `ULimenMenuWidget` | Required base for `CreateMenuWidget`; receives `BindPlayerController`. |
 `DECLARE_WIDGET_ACCESSORS` | Macro generating show, hide, visibility and getter functions for a widget member. |
 `ActiveWidget` | Weak pointer to the last widget successfully shown through `ShowWidget_Internal`. |
 `WidgetList` | Weak set of widgets created through the factory functions. |
 `CurrentGameplayWidget` | Private weak pointer filled by `ShowGameplayWidget`. |

## Lifecycle & Data Flow

### Initialization

The constructor enables ticking while paused and clears the force-hide flag.

`UpdateWidgets(PlayerController, Pawn)` runs these steps:

1. `DestroyWidgets()`
2. `InitializeWidgets()`
3. Marks widgets as initialized.
4. `HudInitialized(PlayerController)`

The `Pawn` argument is not used. Query `GetOwningPawn()` if you need the pawn.

`UpdateWidgets` is called by [`ALimenPlayerControllerBase`](limen-game-framework-system-player-control.md) from `ClientSetHUD_Implementation`, `SetPawn` and `OnRep_PlayerState`. Widgets therefore exist as soon as the HUD is created, even without a pawn.

### Runtime Execution

**Creation**

 Function | Behavior |
 :--- | :--- |
 `CreateHudWidget<T>(Class)` | Returns `nullptr` for a null class. Otherwise creates the widget, binds the player controller and tracks it. |
 `CreateMenuWidget<T>(Class)` | The same for menu widgets. |
 `...StrongPtr(UClass*)` | Wraps the result in a `TStrongObjectPtr`. |
 `...StrongPtr(TSoftClassPtr)` | Loads the class synchronously first. |

Creation does not show the widget.

**Visibility**

A change is allowed only if the widget is valid, the world is not tearing down and the HUD is not force-locked.

* `ShowWidget_Internal` shows a hidden widget and, on success, makes it the active widget.
* `HideWidget_Internal` hides a showing widget. If that widget is the active one, `ActiveWidget` is cleared.
* `ShowHUD` (overrides the engine) calls `ShowActiveWidget`. It does not call `AHUD::ShowHUD`.
* `HideHUD` calls `HideActiveWidget`.

`HideActiveWidget` bypasses `HideWidget_Internal` on purpose: it hides the widget but keeps the `ActiveWidget` reference, so a following `ShowHUD` or `ShowActiveWidget` restores it. Hiding the same widget through its generated accessor clears the reference instead, and `ShowHUD` then has nothing to restore.

**Force flag**

`ForceHUDState(true)` blocks both showing and hiding through the functions above. It does not hide anything already visible. Hide first, then lock. The flag survives widget rebuilds. The gameplay widget functions below do not check it.

**Gameplay widget slot**

The HUD has one slot for a transient gameplay UI.

`ShowGameplayWidget(Widget)`:

1. If `Widget` is `nullptr`, calls `HideCurrentGameplayWidget()` and returns.
2. If `Widget` is already current, returns without doing anything, even if it was hidden by other code.
3. Otherwise hides the previous widget, stores the new one, assigns the owning player controller and calls `ShowWidget()`.

`HideCurrentGameplayWidget()` hides the current widget and clears the slot. `GetCurrentGameplayWidget<T>()` returns it cast to `T`, which must derive from `ULimenWidget`.

The slot does not add the widget to `WidgetList` or make it the active widget, so `HideHUD` does not affect it.

**Widget queries**

`GetActiveWidget()` returns the active widget. `GetWidgetList()` copies the tracked set into an array, which can contain `nullptr` for collected widgets. `GetWidgetListRef()` exposes the set itself.

### Teardown

`EndPlay` calls `DestroyWidgets`, then `Super`. The base `DestroyWidgets`:

1. Calls `RemoveFromParent()` on every valid widget in a copy of `WidgetList`.
2. Empties `WidgetList`.
3. Resets `ActiveWidget` and the gameplay widget slot.

Subclasses that hold strong pointers should release them with `CleanupWidget` and then call `Super`. `CleanupWidget` removes the widget from the list and from its parent, and the `TStrongObjectPtr` overload also releases the reference. The base implementation does not call `RemoveWidgetFromList` for the entries it empties.

## Decoupling & Extension Points

 Virtual | Purpose |
 :--- | :--- |
 `InitializeWidgets` | Create widgets. |
 `DestroyWidgets` | Release widgets. |
 `HudInitialized` | Show the initial widgets and wire them up. |
 `CanSwitchWidgetVisibility` | Add project rules that block visibility changes. |
 `AddWidgetToList` / `RemoveWidgetFromList` | Observe widget tracking. |
 `HideHUD`, `GetActiveWidget`, `GetWidgetList`, `GetWidgetListRef` | Customize behavior and queries. |

## Limitations & Edge Cases

* The HUD tracks widgets weakly. Keep your own strong reference (`TStrongObjectPtr` or a `UPROPERTY`).
* `UpdateWidgets` can run many times per session. Each run removes the tracked widgets and creates new ones, so keep persistent UI state outside the widgets. Strong pointers that are not released or reassigned keep old widgets alive.
* A widget passed to `ShowGameplayWidget` that was not created by a factory function is not removed from its parent by `DestroyWidgets`.
* `CreateHudWidget` and `CreateMenuWidget` dereference the result of `CreateWidget` without a check.
* The `Type` argument of `DECLARE_WIDGET_ACCESSORS` is unused; the generated getter returns `ULimenWidget*` unless you pass a template argument.
* `HideHUD` and `ShowHUD` act on the single active widget only, not on every tracked widget.

## Related

* [Quick Start: HUD Widgets](limen-game-framework-quickstart-hud-widgets.md)
* [Player Control](limen-game-framework-system-player-control.md)
* [Module Overview](limen-game-framework-overview.md)
