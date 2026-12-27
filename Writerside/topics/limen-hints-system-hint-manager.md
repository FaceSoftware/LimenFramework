# Hint Manager

 | |
 :--- | :--- |
 **Module** | `LimenHints` |
 **Entry Point** | `ALimenHintsManager` (actor in a level) |
 **Dependencies** | `LimenCore` (`ALimenGameplayManager`), `LimenWidgets`, `Engine` |

## Overview & Problem Solved

A game usually has several tutorial hints that share one widget style and must be switched on or off together. `ALimenHintsManager` takes a list of hint classes, creates one instance of each, gives them all the same widget class, and forwards a global enabled state to them.

Use it when hints belong to the level or game mode as a whole. For a hint tied to a location, use [Hint Triggers](limen-hints-system-hint-triggers.md). Trigger hints are not affected by the manager.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenHintsManager`](limen-hints-api-a-limen-hints-manager.md) | Creates, owns, and toggles the hints. |
 [`ALimenGameplayManager`](limen-core-api-limen-gameplay-manager.md) | Base class from `LimenCore`. |
 [`ULimenHint`](limen-hints-api-u-limen-hint.md) | Each managed hint. See [Hint Lifecycle](limen-hints-system-hint-lifecycle.md). |
 [`ULimenHintWidget`](limen-hints-api-u-limen-hint-widget.md) | The widget class shared by all managed hints. |

### Members

 Member | Access | Description |
 :--- | :--- | :--- |
 `HintClasses` | Protected, `EditAnywhere`, Category `Limen` | `TArray<TSoftClassPtr<ULimenHint>>`. The hints to create. |
 `HintWidgetClass` | Protected, `EditDefaultsOnly`, Category `Limen` | `TSoftClassPtr<ULimenHintWidget>`. Set it in a Blueprint subclass or with `SetHintWidgetClass()`. |
 `Hints` | Protected, not a `UPROPERTY` | `TArray<TStrongObjectPtr<ULimenHint>>`. The strong pointers keep the hints alive. |
 `bHintsEnabled` | Protected | Global state, `false` by default. Read with `AreHintsEnabled()`. |

All public functions are C++ only. None is exposed to Blueprint.

 Function | Behavior |
 :--- | :--- |
 `SetHintWidgetClass(InClass)` | Replaces `HintWidgetClass`. Affects hints only at the next `InitializeHints()`. |
 `InitializeHints()` | Loads and creates the hints. See below. |
 `EnableHints()` | If disabled, calls `Enable()` on every hint, then sets the flag. |
 `DisableHints()` | If enabled, calls `Disable()` on every hint, then clears the flag. |
 `AreHintsEnabled()` | Returns the flag. |
 `GetHint<HintClass>()` | Returns the first managed hint that casts to `HintClass`, or `nullptr`. `HintClass` must derive from `ULimenHint`, which is checked at compile time. |

## Lifecycle & Data Flow

### 1. Initialization

The manager does not override `BeginPlay` or `Start`. **Nothing in `LimenHints` calls `InitializeHints()`**, so your code, or a subclass, must call it.

`InitializeHints()` does the following:

1. `ensureAlways` that `HintWidgetClass` is not empty.
2. For each entry in `HintClasses`: asserts with `check` that the entry is not empty, loads the class synchronously, and creates the hint with the manager as its outer.
3. Asserts with `check(HintWidgetClass != nullptr)`. This runs before the widget class is loaded in the next step.
4. For each hint: assigns the synchronously loaded widget class, calls `Initialize()`, then calls `Enable()` or `Disable()` according to the current global state.

Because the global state starts disabled, hints are normally created hidden.

<!-- TODO: verify whether TSoftClassPtr != nullptr only tests for an empty path; if it tests for a loaded class, the check in InitializeHints would assert for a widget class that is not yet in memory -->

### 2. Runtime Execution

`EnableHints()` enables every hint. Each hint that has never attempted to show does so at once, so **all such hints appear at the same time**. If a hint should wait for a condition, call `ShowHint()` in its `SetupShowHint()` override while it is still disabled. That uses up the automatic show. Then call `ShowHint()` again from your own event.

`DisableHints()` hides every hint. Each visible hint broadcasts `OnHintDismissed`.

Both functions update `bHintsEnabled` **after** the loop. A handler that runs during `DisableHints()` still reads `true` from `AreHintsEnabled()`, and an `EnableHints()` call from that handler returns without doing anything.

The global state is stored before hints exist: `EnableHints()` followed by `InitializeHints()` creates the hints already enabled.

The flag is not enforced on each hint. `Enable()` and `Disable()` are public on `ULimenHint`, so code that gets a hint through `GetHint` can enable it while the manager is disabled. A hint disabled that way stays disabled when `EnableHints()` is called on an already enabled manager.

### 3. Teardown

`EndPlay` calls the base implementation, calls `ReleaseWidget()` on every hint, and then empties `Hints`. Widgets are removed from their parent without a call to `Disable()` or `HideWidget()`, and no dismissal is broadcast.

## Decoupling & Extension Points

* **Subclassing:** `HintClasses`, `Hints`, `HintWidgetClass`, and `bHintsEnabled` are protected, and `EndPlay` can be overridden. The hint-specific functions (`InitializeHints`, `EnableHints`, `DisableHints`) are **not** virtual.
* **Hint behavior:** vary it through `ULimenHint` subclasses listed in `HintClasses`. The manager needs no change.
* **Saving dismissed hints:** see [Saveable Hints](limen-game-saves-system-saveable-hints.md) in `LimenGameSaves`.
* **Player preference:** see [Tutorial Messages](limen-game-settings-system-hints.md) in `LimenGameSettings`.

## Limitations & Edge Cases

* **Call `InitializeHints()` once.** It appends to `Hints` without emptying it, so a second call creates duplicates, and `GetHint` keeps returning the old instance.
* **Call it after a player controller exists.** Earlier calls create hints without widgets. If hints are enabled at that point, their automatic show is lost.
* **Bad entries assert.** An empty entry in `HintClasses` hits a `check`. An entry that fails to load passes a null class to `NewObject`, which also asserts. Abstract classes cannot be instantiated.
* **Synchronous loading.** All classes load on the calling thread, which can hitch.
* **No re-show after a toggle.** `DisableHints()` then `EnableHints()` does not bring hidden hints back.
* **A toggle looks like a dismissal.** `DisableHints()` and `HideHint()` broadcast the same parameterless `OnHintDismissed`. A listener must check the hint's `GetHintWidget()` to tell them apart: it is still set after `DisableHints()` and `nullptr` after `HideHint()`. A listener that persists dismissals without this check also records hints that were only switched off.
* **No registration of single hints.** There is no public function to add or remove a hint at runtime.
* **One manager per class.** Rules for duplicate instances come from the base class. See [`ALimenGameplayManager`](limen-core-api-limen-gameplay-manager.md).
<!-- TODO: verify ALimenGameplayManager (LimenCore module, outside this module) duplicate handling and lookup API -->
* **No replication.** Each machine that needs hints must initialize and toggle its own.

## Related

* [Quick Start: Hint Manager](limen-hints-quickstart-hint-manager.md)
* [Module Overview](limen-hints-overview.md)
