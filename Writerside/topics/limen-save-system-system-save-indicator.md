# Save Indicator

 | |
 :--- | :--- |
 **Module** | `LimenSaveSystem` |
 **Entry Point** | `ULimenSaveSubsystem`, configured by `ULimenSaveSystemDeveloperSettings` |
 **Dependencies** | `UMG`, `DeveloperSettings`, `LimenWidgets` (`ULimenWidget`) |

## Overview & Problem Solved

Players should know when the game is writing a save. This system shows a widget of your choice for the duration of an asynchronous save, without any code at the call site.

It covers `SaveDataAsync` only. Synchronous saves and all loads leave it hidden. For other presentation, such as a loading indicator or a failure message, bind to `OnSaveStateChanged` (see [Slot Persistence](limen-save-system-system-slot-persistence.md)).

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenSaveSystemDeveloperSettings`](limen-save-system-api-ulimen-save-system-developer-settings.md) | Holds `SaveWidgetClass`. Shown under **Project Settings → Game → Limen - Save System**. |
 [`ULimenSaveWidget`](limen-save-system-api-ulimen-save-widget.md) | Base class of the indicator. Declares the `SaveStarted` and `SaveFinished` Blueprint events. |
 [`ULimenSaveSubsystem`](limen-save-system-api-ulimen-save-subsystem.md) | Creates, owns, shows, and hides the widget. |

The settings class is declared `UCLASS(Config="Limen")`, so its values belong to the `Limen` config branch. It does not declare `DefaultConfig`.

<!-- TODO: verify whether editing this setting in Project Settings writes to Config/DefaultLimen.ini or only to the local Saved config, since the class lacks DefaultConfig -->

`SaveStarted` and `SaveFinished` are `BlueprintImplementableEvent`s. A C++ subclass cannot override them; implement them in a Widget Blueprint.

## Lifecycle & Data Flow

1. **Initialization:** `ULimenSaveSubsystem::Initialize` reads `SaveWidgetClass`. If it is set, the subsystem creates one widget named `SaveWidget`, keeps it in a `TStrongObjectPtr`, and binds to its `OnLimenAnimationFinished` delegate. If creation fails, it logs a warning instead. If the class is not set or creation fails, saving works without an indicator.
2. **Save starts:** The subsystem calls `ShowWidget()`, then `SaveStarted`, and records that the widget should be visible.
3. **Save finishes:** It calls `SaveFinished`, then `HideWidget()`, and records that the widget should be hidden. This happens for failed saves too.
4. **Animation reconciliation:** When a visibility animation finishes, the subsystem compares the result with the recorded intent. If the widget became visible but should be hidden, it calls `HideWidget()`. If it became hidden but should be visible, it calls `ShowWidget()`. This covers a save that ends before the show animation does, or starts before the hide animation does.
5. **Teardown:** `Deinitialize` unbinds the delegate, calls `HideAndRemoveFromParent()`, and releases the widget.

`ShowWidget`, `HideWidget`, `HideAndRemoveFromParent`, and `OnLimenAnimationFinished` come from `ULimenWidget` in the `LimenWidgets` module. This module never calls `AddToViewport` itself.

<!-- TODO: verify whether ULimenWidget::ShowWidget (LimenWidgets, outside this module) adds the widget to the viewport, and when OnLimenAnimationFinished fires for a widget without animations -->

## Decoupling & Extension Points

- **Swap the look** by changing `SaveWidgetClass`. No code depends on a concrete widget Blueprint.
- **React in Blueprint** through `SaveStarted` and `SaveFinished`, for example to start and stop a spinner.
- **Replace the indicator entirely** by leaving the setting empty and binding your own UI to `OnSaveStateChanged`.

`SaveFinished` carries no success value. Use `OnSaveStateChanged` to tell `SavingComplete` from `SavingFailed`.

## Limitations & Edge Cases

- **Short saves.** The indicator is asked to hide as soon as the save completes. The module enforces no minimum display time.
- **Created once.** The widget is made when the subsystem initializes. Changing the setting at runtime has no effect until a new game instance starts, and the module does not recreate or reattach the widget after map travel.
- **Owning player.** The widget is created from the world, not from a player controller, during game instance startup. Do not rely on it having an owning player.
- **No accessor.** The widget pointer is private, so other code cannot reach the instance.
- **Creation failure.** If `CreateWidget` returns null, the subsystem logs `Failed to create save widget of class '<Class>'.` as a warning under `LogLimenSaveSubsystem` and continues without an indicator. It does not retry.

## Related

* [Quick Start: Save Indicator](limen-save-system-quickstart-save-indicator.md)
* [Slot Persistence](limen-save-system-system-slot-persistence.md)
* [Module Overview](limen-save-system-overview.md)
