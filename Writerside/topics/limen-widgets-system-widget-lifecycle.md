# Widget Lifecycle

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Entry Point** | `ULimenWidget` |
 **Dependencies** | `UMG`, `Slate`, `SlateCore`; `LimenCore` (private, logging) |

## Overview & Problem Solved

A plain `UUserWidget` leaves you to manage viewport insertion, visibility, animation timing, and "the hide has finished" callbacks yourself. `ULimenWidget` puts these behind `ShowWidget` and `HideWidget`:

* Adds the widget to the viewport on first show, at a configured Z-order.
* Switches between a configurable *visible* and *hidden* Slate visibility.
* Plays optional `ShowAnimation` and `HideAnimation` widget animations.
* Runs one-shot completion callbacks and broadcasts state delegates.

Use it as the base class for any widget that is shown and hidden repeatedly. Hiding does **not** remove the widget. It stays attached with its hidden visibility until you call `HideAndRemoveFromParent()` or `RemoveFromParent()`.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenWidget`](limen-widgets-api-ulimen-widget.md) | Abstract, Blueprintable base with the show/hide state machine. |
 `FLimenWidgetVisibilityChanged` | Native multicast `(const bool bIsVisible)`. Used by `OnLimenVisibilityChanged` and `OnLimenAnimationFinished`. |
 `FLimenWidgetShown` / `FLimenWidgetHidden` | Native single-cast completion callbacks. |
 `FLimenBlueprintWidgetHidden` | Dynamic single-cast completion callback for `HideWidgetWithCallback`. |

### Defaults

 Setting | `ULimenWidget` value | Notes |
 :--- | :--- | :--- |
 `DefaultVisibleState` | `Visible` | `EditAnywhere`; applied by `ShowWidget`. |
 `DefaultHiddenState` | `Collapsed` | `EditAnywhere`; applied when a hide completes. |
 `WidgetLevel` | `0` | Passed to `AddToViewport`. Set with `SetWidgetLevel` in the constructor. |
 Focusable | `false` | Set in the constructor. |

### Z-order convention

The header documents this layout for `WidgetLevel`:

 Range | Use |
 :--- | :--- |
 0–9 | HUD |
 10–19 | Menus |
 20–39 | Popups |
 40–49 | Loading screens |

The code does not enforce these ranges.

### Animations

Name the widget animations in your Widget Blueprint exactly `ShowAnimation` and `HideAnimation`. Both use `BindWidgetAnimOptional`. A missing animation makes that transition complete synchronously.

### Blueprint access

`ShowWidget`, `ForceShowWidget`, `HideWidget(bSkipAnimation, bForce)`, `ForceHideWidget`, `HideWidgetWithCallback`, `IsShowing`, `IsHiding`, and the two duration getters are `BlueprintCallable`. Everything else is C++ only.

## Lifecycle & Data Flow

### 1. Initialization

The constructor sets the defaults and calls `SetVisibilityInternal(Visible)`. A new, unattached widget is neither "showing" nor "hiding", because both queries require a parent or viewport presence. `NativeConstruct` binds an internal (currently empty) visibility handler to `OnLimenVisibilityChanged`.

### 2. State queries

 Function | Returns `true` when |
 :--- | :--- |
 `IsShowing()` | The widget has a parent or is in the viewport **and** `GetVisibility() == DefaultVisibleState`. |
 `IsHiding()` | The widget has a parent or is in the viewport **and** `GetVisibility() == DefaultHiddenState`. |
 `IsAnimating()` | A show or hide animation is running. |

`IsHiding()` means "is hidden". While `HideAnimation` plays, the visibility has not changed yet, so `IsShowing()` is still `true` and `IsHiding()` is still `false`.

### 3. `ShowWidget(bool bSkipAnimation)`

1. Returns `false` if an animation is running.
2. If the widget has no parent and is not in the viewport, calls `ShowWidgetMethod()` (default: `AddToViewport(WidgetLevel)`) and logs the Z-order to `LogLimenCore`. Otherwise returns `false` if already showing.
3. Cancels any pending removal, sets `DefaultVisibleState`, calls `WidgetVisible()`, broadcasts `OnLimenVisibilityChanged(true)`.
4. Plays `ShowAnimation` if present and not skipped. Otherwise finishes immediately.
5. On finish: clears the animating flag, runs the pending `FLimenWidgetShown`, broadcasts `OnLimenAnimationFinished(true)`. If `HideAndRemoveFromParent()` was called during the animation, it then calls `HideWidget()`.

### 4. `HideWidget(bool bSkipAnimation, bool bForce)`

1. Proceeds if `bForce` is set, or if the widget is neither animating nor already hidden. Otherwise returns `false`.
2. Starts `HideAnimation` if present and not skipped.
3. Calls `WidgetHidden()` **at the start** of the hide, not at the end.
4. If no animation was scheduled, finishes immediately.
5. Broadcasts `OnLimenVisibilityChanged(false)` and returns `true`.
6. On finish: clears the animating flag, calls `HideWidgetMethod()` (default: `SetVisibility(DefaultHiddenState)`), runs the Blueprint then the native hidden callback, broadcasts `OnLimenAnimationFinished(false)`, and performs any pending removal.

The delegate order therefore depends on whether a hide animation runs:

 Hide type | Order |
 :--- | :--- |
 Animated | `WidgetHidden()` → `OnLimenVisibilityChanged(false)` → *(animation)* → callbacks → `OnLimenAnimationFinished(false)` |
 Instant | `WidgetHidden()` → callbacks → `OnLimenAnimationFinished(false)` → `OnLimenVisibilityChanged(false)` |

`HideWidget` does not require the widget to be attached. An unattached widget still receives the hidden visibility and returns `true`.

### 5. Callback variants

 Call | Already in target state | While animating | Otherwise |
 :--- | :--- | :--- | :--- |
 `ShowWidget(const FLimenWidgetShown&)` | Runs the callback immediately | Returns; callback is **dropped** | Stores it and shows |
 `HideWidget(const FLimenWidgetHidden&, bool bForce)` | Runs immediately (unless `bForce`) | Returns; callback is **dropped** (unless `bForce`) | Stores it and hides |
 `HideWidgetWithCallback(FLimenBlueprintWidgetHidden)` | Runs immediately | Returns; callback is **dropped** | Stores it and hides |

There is one slot per callback type. A later request replaces the stored callback.

### 6. `HideAndRemoveFromParent()`

 State when called | Behavior |
 :--- | :--- |
 No parent and not in the viewport | Calls `RemoveFromParent()` only; visibility is unchanged. |
 A show animation is running | Marks a pending removal. When the show finishes, the widget hides and is then removed. |
 A hide animation is running | Marks a pending removal. The widget is removed when the hide finishes. |
 Already hidden | Removes the widget immediately. |
 Otherwise | Calls `HideWidget` with a callback that removes the widget. |

A pending removal is cancelled by `ForceShowWidget`, by `NativeDestruct`, or by a `ShowWidget` call that gets past its animation check. A plain `ShowWidget` during the running animation returns `false` and does not cancel it.

### 7. Other operations

 Function | Behavior |
 :--- | :--- |
 `ForceShowWidget(bSkip)` | Cancels a pending removal, stops and flushes `HideAnimation`, then calls `ShowWidget`. It does not interrupt a running show. |
 `ForceHideWidget(bSkip)` | Stops and flushes `ShowAnimation`, then calls `HideWidget` without `bForce`. |
 `ToggleWidgetVisibility()` | Hides if `IsShowing()`, otherwise shows. |
 `StopShowAnimationWithFlush()`, `StopHideAnimationWithFlush()`, `StopAllAnimationsWithFlush()` | Stop the animation(s) and call `FlushAnimations()`. |
 `GetShowAnimationDuration()`, `GetHideAnimationDuration()` | Animation end time, or `0` without an animation. |
 `IsWidgetValid<T>(...)` | Static helper. Returns the valid instance cast to `T`, or creates one with `CreateWidget` when `bCreateIfNot` is set. |

`IsWidgetValid` neither stores nor shows the new widget, so assign the result. It triggers `check` if creation fails (for example, a null controller or class).

### 8. Teardown

`NativeDestruct` clears the pending removal, unbinds all three pending callbacks, removes the delegate bindings **owned by this widget** (external bindings survive), stops all animations, and clears the animating flag. Removing a widget with `RemoveFromParent()` in the middle of an animation therefore discards its pending callbacks.

## Decoupling & Extension Points

 Hook | Access | Use |
 :--- | :--- | :--- |
 `WidgetVisible()` | protected virtual | React when a show starts. |
 `WidgetHidden()` | protected virtual | React when a hide starts. |
 `ShowWidgetMethod()` | private virtual | Change how the widget is attached, for example `AddToPlayerScreen`. |
 `HideWidgetMethod()` | private virtual | Change what happens when a hide completes. |
 `HideAndRemoveFromParent()` | public virtual | Change removal behavior. |
 `IsShowing()`, `IsHiding()` | public virtual | Change state reporting. |

C++ allows subclasses to override private virtual functions, although they cannot call the base implementation.

External code should observe `OnLimenVisibilityChanged` and `OnLimenAnimationFinished`. Both are native delegates and are not Blueprint assignable.

## Limitations & Edge Cases

<!-- TODO: verify in-engine that StopAnimation followed by FlushAnimations fires the animation-finished delegate, as the ForceShowWidget/ForceHideWidget notes below assume. -->

* Game thread only. Nothing is replicated.
* `ShowWidget` on a child widget that already has `DefaultVisibleState` returns `false` without calling `WidgetVisible()` or broadcasting.
* If other code calls `SetVisibility` with a third value, both `IsShowing()` and `IsHiding()` return `false`.
* The show path dereferences `ShowAnimationHandle.GetAnimationState()` without a null check. The hide path checks it.
* `HideWidget(..., /*bForce=*/true)` does not stop a running animation. The earlier animation's completion handler can still fire afterward.
* If a removal is pending during a show animation, `ForceHideWidget` flushes the show, which starts the hide for the removal. `ForceHideWidget` then returns `false` and its `bSkipAnimation` argument has no effect.
* `ForceShowWidget` flushes the interrupted hide, so a pending hidden callback can run even though the widget is shown again. If `HideAndRemoveFromParent()` started that hide, the callback is the removal itself; the following `ShowWidget` then adds the widget to the viewport rather than to its former parent.
* `SetWidgetLevel` only matters before the widget is added to the viewport. `GetWidgetLevel` returns `uint8`, while the stored value is `int32`.
* `ShowAllChildren()`, `HideAllChildren()`, and `DestroyWidgetInternal()` are private and have no external callers in the module. Showing or hiding a parent does not call show or hide on its children.

## Related

* [Quick Start: Widget Lifecycle](limen-widgets-quickstart-widget-lifecycle.md)
* [Module Overview](limen-widgets-overview.md)
