# Hint Lifecycle

 | |
 :--- | :--- |
 **Module** | `LimenHints` |
 **Entry Point** | `ULimenHint` (subclass), presented by `ULimenHintWidget` |
 **Dependencies** | `LimenWidgets`, `UMG`, `Engine`, `CoreUObject` |

## Overview & Problem Solved

Tutorial text usually needs the same bookkeeping everywhere: create a widget, show it once, do not show it again, and tell interested code when the player has dismissed it. `ULimenHint` holds that bookkeeping. Your subclass supplies the text and decides when the hint goes away.

Use this system directly when your own code should own a single hint. Use the [Hint Manager](limen-hints-system-hint-manager.md) for a set of hints that are toggled together, or [Hint Triggers](limen-hints-system-hint-triggers.md) for a hint tied to a place in the level.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenHint`](limen-hints-api-u-limen-hint.md) | `Abstract`, `Blueprintable`, `BlueprintType` object. Owns the widget instance and the enabled, show-attempted, and has-been-visible flags. |
 [`ULimenHintWidget`](limen-hints-api-u-limen-hint-widget.md) | Derives from `ULimenWidget` (`LimenWidgets`). Stores `Title` and `Text` as protected `BlueprintReadOnly` properties. |
 [`FHintDelegate`](limen-hints-api-f-hint-delegate.md) | Type of `ULimenHint::OnHintDismissed`. Native multicast, so it can be bound from C++ only. |

The hint knows the widget only through `ULimenHintWidget` and its base class. Layout, style, and animations stay in your Widget Blueprint.

### Hint state

 State | Default | Meaning |
 :--- | :--- | :--- |
 `bIsEnabled` | `false` | Whether the hint may be shown. No public getter. |
 `bHasTriedToShowHint` | `false` | Set by the first `ShowHint()` call, whether or not anything appeared. Controls the automatic show. No public getter. |
 `bHasBeenVisible` | `false` | Set only after `ShowHint()` has called `ShowWidget()`. Never reset. Read with `HasEverBeenVisible()`. |
 `HintWidgetClass` | `nullptr` | Set with `SetHintWidgetClass()`. |
 `HintWidgetInstance` | `nullptr` | Created by `Initialize()`, released by `HideHint()` or `ReleaseWidget()`. Read with `GetHintWidget()`. |

## Lifecycle & Data Flow

### 1. Initialization

Construct the hint with an outer that can resolve a world, such as an actor. `GetWorld()` on the hint is resolved through its outer. Then call `SetHintWidgetClass()` followed by `Initialize()`.

`Initialize()` returns silently, without logging, if any of these is true:

* a widget instance already exists;
* no widget class is set;
* `GetWorld()` returns `nullptr`;
* the world has no first player controller.

Otherwise it calls `CreateWidget` with the **first player controller** as owner. If creation succeeds, it calls these hooks once, in this order:

1. `PreSetup()`
2. `SetupShowHint()`
3. `SetupHideHint()`

All three are empty in the base class.

### 2. Enabling

`Enable()` does nothing if the hint is already enabled. Otherwise it sets the enabled flag and, only if no show was ever attempted, calls `ShowHint()`.

### 3. Showing

`ShowHint()` is protected. It runs these steps:

1. Sets `bHasTriedToShowHint` to `true`, before any check.
2. Returns if the hint is disabled.
3. Returns if there is no widget instance.
4. Returns if the widget reports `IsShowing()`.
5. Calls the virtual `SetHintText(Title, Body)` to get the text.
6. Passes the text to `ULimenHintWidget::SetHintText`, then calls `ShowWidget()`.
7. Sets `bHasBeenVisible` to `true`.

Text is requested each time the hint is actually shown, so it can depend on current state such as the active key binding.

### 4. Hiding and dismissing

 Call | Widget | Widget reference | Enabled flag | `OnHintDismissed` |
 :--- | :--- | :--- | :--- | :--- |
 `Disable()` (public) | `HideWidget()` | Kept | Set to `false` | Broadcast if the widget was showing |
 `HideHint()` (protected) | `HideAndRemoveFromParent()` | Released | Unchanged | Broadcast if the widget was showing |
 `ReleaseWidget()` (public) | `RemoveFromParent()` | Released | Unchanged | Never broadcast |

`Disable()` does nothing if the hint is already disabled. "Was showing" means that the widget reported `IsShowing()` just before it was hidden.

`HideHint()` clears the widget reference **before** it hides the widget and broadcasts. Inside an `OnHintDismissed` handler, `GetHintWidget()` is therefore `nullptr` after `HideHint()` and still set after `Disable()`. A listener can use this to tell the two apart.

`ReleaseWidget()` is for teardown. It does nothing without a valid widget instance. The hint manager and the hint trigger call it from `EndPlay`.

The module has no timeout or input binding, and never calls `HideHint()` itself. A shown hint stays on screen until your code calls `Disable()` or `ReleaseWidget()`, your subclass calls `HideHint()`, or the owning manager or trigger leaves play.

### 5. Teardown

The widget instance and widget class are `UPROPERTY` members, so they live as long as the hint keeps them. The hint does not override `BeginDestroy`, does not remove its widget when destroyed, and never clears `OnHintDismissed`. The owner of the hint must hold a strong reference to it, and should call `ReleaseWidget()` when the owner goes away. A widget that is in the viewport is not removed just because the hint is collected.

## Decoupling & Extension Points

 Virtual (protected) | Intended use |
 :--- | :--- |
 `SetHintText(FText& OutTitle, FText& OutBody)` | Supply the title and body. The base leaves both empty. |
 `PreSetup()` | Prepare the newly created widget. |
 `SetupShowHint()` | Bind the events that should call `ShowHint()`. |
 `SetupHideHint()` | Bind the events that should call `HideHint()`. |

None of these is a `UFUNCTION`, and the class declares no `BlueprintNativeEvent`. Although `ULimenHint` is `Blueprintable`, a Blueprint subclass cannot override the text or the hooks. Put that logic in a C++ subclass.

On the widget side, a C++ subclass of `ULimenHintWidget` can override virtual functions inherited from `ULimenWidget`. The module's test fixture overrides `IsShowing()`, `IsHiding()`, `ShowWidgetMethod()`, and `RemoveFromParent()`.

`OnHintDismissed` is the outward extension point. Bind it with a weak-safe method such as `AddUObject`. Do not capture a strong pointer to the hint in a lambda bound to its own delegate, because the hint would then keep itself alive.

## Limitations & Edge Cases

* **One automatic show.** Only the first `ShowHint()` attempt is automatic. After `Disable()` and `Enable()`, the hint stays hidden unless your subclass calls `ShowHint()` again.
* **The attempt can be lost.** If `Initialize()` failed, the first `Enable()` still marks the attempt. Initializing successfully later does not show the hint automatically.
* **Hooks run while disabled.** Calling `ShowHint()` from a setup hook shows nothing and uses up the automatic show. Later explicit `ShowHint()` calls still work.
* **`HasEverBeenVisible()` means `ShowWidget()` was called.** A failed attempt leaves it `false`. It does not check that the widget was in the viewport, so it can be `true` although the player saw nothing.
* **`Disable()` counts as dismissal.** A visible hint that is disabled, for example by a global toggle, broadcasts `OnHintDismissed`. Check `GetHintWidget()` in the handler to tell it apart from `HideHint()`, as described under *Hiding and dismissing*.
* **After `HideHint()` or `ReleaseWidget()`.** `ShowHint()` does nothing until `Initialize()` creates a new widget. That call also runs the three setup hooks again, so guard against binding twice.
* **Changing the widget class.** `SetHintWidgetClass()` does not replace an existing widget instance.
* **First player only.** In split screen the widget belongs to the first player controller. `CreateWidget` requires a local player controller, so a server whose first player controller is remote cannot create the widget.
* **Viewport.** The module never calls `AddToViewport`. If your widget does not appear, add it to the viewport in `PreSetup()`.
* **Threading.** Widget and object calls belong on the game thread.

<!-- TODO: verify in ULimenWidget (LimenWidgets, outside this module) whether ShowWidget adds the widget to the viewport, how IsShowing treats a newly created widget, and what HideWidget and HideAndRemoveFromParent do -->

## Related

* [Quick Start: Hint Lifecycle](limen-hints-quickstart-hint-lifecycle.md)
* [Module Overview](limen-hints-overview.md)
