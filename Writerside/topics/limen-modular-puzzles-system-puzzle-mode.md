# Puzzle Mode

 | |
:--- | :--- |
**Module** | `LimenModularPuzzles` |
**Entry Point** | `ULimenPuzzleModeListener` |
**Dependencies** | `Core`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

While a player is working on a close-up puzzle, a game usually needs to change input, camera, or UI. `ULimenPuzzleModeListener` is a single place to record "puzzle mode is on, for this actor" and to notify whoever needs to react.

It only stores state and broadcasts. It does not change input, camera, or UI itself. Your code decides when to enter and leave; the one exception is that the listener leaves on its own when the puzzle actor ends play.

It is independent of [Puzzle Evaluation](limen-modular-puzzles-system-puzzle-evaluation.md). The puzzle actor can be any `AActor`, with or without a puzzle controller.

## Architecture & Key Components

 Type | Role |
:--- | :--- |
[`ULimenPuzzleModeListener`](limen-modular-puzzles-api-ulimen-puzzle-mode-listener.md) | Actor component that holds the mode flag and the puzzle actor. |
`FPuzzleModeStateDelegate` | Type of `OnPuzzleModeChanged`, with `const bool bPuzzleModeActive` and `AActor* PuzzleActor`. |

 State | Default | Access |
:--- | :--- | :--- |
`bCurrentPuzzleMode` | `false` | `IsPuzzleModeActive()` |
`CurrentPuzzleActor` (weak pointer) | Null | None. There is no getter. |

The component can be added to any actor. A player controller or player pawn is the usual choice, because the reactions are per player.

## Lifecycle & Data Flow

### Initialization

The constructor disables ticking and sets the mode to inactive. The class overrides neither `BeginPlay` nor `EndPlay`.

### Runtime Execution

`SetPuzzleMode(bPuzzleMode, PuzzleActor)` runs these steps:

1. When entering, rejects a null or invalid `PuzzleActor`: it logs a warning to `LogTemp` and changes nothing.
2. Determines the actor to store: `PuzzleActor` when entering, null when leaving.
3. Returns if both the mode flag and the stored actor would stay the same.
4. Removes its `OnEndPlay` binding from the previous puzzle actor.
5. Stores the flag and actor, and binds to the new actor's `OnEndPlay`.
6. Broadcasts `OnPuzzleModeChanged(bPuzzleMode, PuzzleActor)` with the arguments you passed.

 Current State | Call | Result |
:--- | :--- | :--- |
Any | `(true, nullptr)` | Warning. State is unchanged, no broadcast. |
Inactive | `(true, X)` | Enters. Broadcasts `(true, X)`. |
Inactive | `(false)` or `(false, X)` | Ignored. |
Active with `X` | `(true, X)` | Ignored. |
Active with `X` | `(true, Y)` | Switches to `Y`. Broadcasts `(true, Y)` with no exit event for `X`. |
Active with `X` | `(false)` | Leaves. Broadcasts `(false, nullptr)`. |
Active with `X` | `(false, X)` or `(false, Y)` | Leaves. Broadcasts `(false, X)` or `(false, Y)`. |

The actor argument of an exit event is whatever the caller passed, not necessarily the actor that was active. Listeners that need the puzzle actor on exit should remember it from the enter event.

### Puzzle Actor End of Play

If the stored puzzle actor raises `OnEndPlay` (destroyed, level unloaded, or play ending), `HandlePuzzleActorEndPlay` calls `SetPuzzleMode(false)`. Listeners receive `(false, nullptr)`. This relies on the engine's actor end-play event, which is raised for actors that have begun play.

### Teardown

The listener has no cleanup of its own. Destroying the component or its owner sends no exit event.

## Decoupling & Extension Points

 Hook | Kind | Purpose |
:--- | :--- | :--- |
`OnPuzzleModeChanged` | `BlueprintAssignable` delegate | React to entering and leaving. This is the main integration point. |
`SetPuzzleMode` | `BlueprintCallable`, not virtual | Drive the mode from interaction code. |
`IsPuzzleModeActive` | `BlueprintCallable` | Gate other gameplay, such as opening menus. |

The class declares no virtual functions of its own and its state is private, so a subclass cannot change the transition rules.

## Limitations & Edge Cases

- **Local only.** Nothing is replicated and there are no RPCs. Call it on the machine that needs to react, usually the owning client.
- **No nesting.** There is one flag and one actor, not a stack. Switching from one puzzle to another sends no exit event, so avoid counted operations such as `SetIgnoreMoveInput(true)` on repeated enters, or leave before entering.
- **No replay for late listeners.** Binding after entering gives no event. `IsPuzzleModeActive()` reports the flag, but the actor cannot be queried.

## Related

* [Quick Start: Puzzle Mode](limen-modular-puzzles-quickstart-puzzle-mode.md)
* [Module Overview](limen-modular-puzzles-overview.md)
