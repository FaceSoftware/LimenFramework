# Hint Triggers

 | |
 :--- | :--- |
 **Module** | `LimenHints` |
 **Entry Point** | `ALimenHintTrigger` (actor in a level) |
 **Dependencies** | `LimenTriggers` (`ALimenTrigger`), `LimenWidgets`, `Engine` |

## Overview & Problem Solved

Many hints belong to a place: explain climbing at the first ledge, or locks at the first door. `ALimenHintTrigger` puts such a hint into the level without extra wiring. You choose a hint class and a widget class, and the hint is enabled when a locally controlled player pawn overlaps the trigger.

For hints that are not tied to a place, or that must follow a global on/off switch, use the [Hint Manager](limen-hints-system-hint-manager.md).

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenHintTrigger`](limen-hints-api-a-limen-hint-trigger.md) | Owns one hint and enables it on overlap. |
 `ALimenTrigger` | Base class from `LimenTriggers`. Declares the `ComponentBeginOverlap` callback that the hint trigger overrides. |
 [`ULimenHint`](limen-hints-api-u-limen-hint.md) | The hint created for this trigger. See [Hint Lifecycle](limen-hints-system-hint-lifecycle.md). |
 [`ULimenHintWidget`](limen-hints-api-u-limen-hint-widget.md) | The widget that displays it. |

<!-- TODO: verify how ALimenTrigger (LimenTriggers, outside this module) creates its collision volume and binds ComponentBeginOverlap -->

### Members

 Member | Access | Description |
 :--- | :--- | :--- |
 `HintClass` | Protected, `EditAnywhere` | `TSoftClassPtr<ULimenHint>`. **Required.** Must be loadable and not `Abstract`. |
 `HintWidgetClass` | Protected, `EditAnywhere` | `TSoftClassPtr<ULimenHintWidget>`. Needed for anything to be displayed. |
 `HintInstance` | Private | `TStrongObjectPtr<ULimenHint>`. Keeps the hint alive. |
 `GetHintInstance<T>()` | Protected, `const` | Returns the hint as `T*`. `T` defaults to `ULimenHint`. With a derived `T`, returns `nullptr` if the hint is not a `T`. |

## Lifecycle & Data Flow

### 1. Initialization: `BeginPlay`

1. Calls `ALimenTrigger::BeginPlay`.
2. Loads `HintClass` synchronously. If nothing loads, or the class is `Abstract`, logs a warning to `LogTemp` and returns. No hint is created: `Hint trigger '<Name>' has no loadable, non-abstract HintClass.`
3. Creates the hint with the trigger as its outer.
4. Loads `HintWidgetClass` synchronously, assigns it, and calls `Initialize()`.

`HintWidgetClass` is not validated. If it is empty, `Initialize()` returns without creating a widget and nothing is logged.

### 2. Runtime Execution: `ComponentBeginOverlap`

1. Ignores the overlap unless the other actor is an `APawn` for which both `IsPlayerControlled()` and `IsLocallyControlled()` are `true`.
2. Calls `Enable()` on the hint, if one was created.

The first eligible overlap shows the hint. `Enable()` does nothing on later overlaps. There is no end-overlap handling, so leaving the volume does not hide the hint.

The override does not call `ALimenTrigger::ComponentBeginOverlap` (the call is commented out). Any behavior that the base class performs there does not happen for hint triggers.

### 3. Teardown: `EndPlay`

Calls the base implementation, calls `ReleaseWidget()` on the hint, and resets the strong pointer. The widget is removed from its parent without a call to `Disable()`, and no dismissal is broadcast.

## Decoupling & Extension Points

* **Hint behavior:** vary it through the `ULimenHint` subclass assigned to `HintClass`. Dismissal rules usually belong in its `SetupHideHint()` override.
* **Trigger behavior:** subclass the trigger. `BeginPlay`, `EndPlay`, and `ComponentBeginOverlap` are virtual. Use `GetHintInstance()` to reach the hint, and bind `OnHintDismissed` after `Super::BeginPlay()`. Check the returned pointer, because it is `nullptr` when `HintClass` is invalid.

## Limitations & Edge Cases

* **Independent of the manager.** `DisableHints()` and the Tutorial Messages setting do not affect trigger hints. They are also not saved by the saveable hints manager.
* **Once per trigger instance.** The hint is shown automatically once while this actor lives. A level reload or streaming the actor in again creates a new hint.
* **Initialization is not retried.** If there is no player controller at `BeginPlay`, which can happen on a network client or with an early-streamed actor, no widget is created and later overlaps show nothing.
* **Multiplayer.** Only a locally controlled pawn enables the hint, so other players' pawns and AI pawns do not. Each client runs its own trigger and hint. A dedicated server has no locally controlled player pawn.
* **Split screen.** Any local player's pawn enables the hint, but the widget belongs to the first player controller.
* **External control.** The hint is private and its accessor is protected. Other actors cannot disable or dismiss it without a subclass.

## Related

* [Quick Start: Hint Triggers](limen-hints-quickstart-hint-triggers.md)
* [Module Overview](limen-hints-overview.md)
