# Puzzle Evaluation

 | |
:--- | :--- |
**Module** | `LimenModularPuzzles` |
**Entry Point** | `ULimenPuzzleController` |
**Dependencies** | `Core`, `CoreUObject`, `Engine`, `NetCore` |

## Overview & Problem Solved

Many puzzles reduce to the same question: given several things that are each on or off, is the puzzle solved? This system separates that question from the objects in the level.

- Each lever, plate, or slot carries a `ULimenPuzzleElementComponent` with an identifier. The element is "on" while the component is active.
- A `UPuzzleDefinition` data asset lists the identifiers and describes how to combine them with boolean nodes.
- A `ULimenPuzzleController` finds the elements, listens for activation changes, evaluates the graph, and replicates the result.

Use it when the solution is a boolean combination of element states, optionally with a timing condition. The system has no concept of input order or numeric values. For a sequence puzzle, track the order in your own code and activate an element when the sequence is correct.

## Architecture & Key Components

 Type | Role |
:--- | :--- |
[`ULimenPuzzleController`](limen-modular-puzzles-api-ulimen-puzzle-controller.md) | Binds elements, evaluates the graph on authority, runs timer gates, replicates `bSolved`, and broadcasts changes. |
[`ULimenPuzzleElementComponent`](limen-modular-puzzles-api-ulimen-puzzle-element-component.md) | Named on/off input. It carries no logic of its own. |
[`UPuzzleDefinition`](limen-modular-puzzles-api-upuzzle-definition.md) | Data asset with `PuzzleElementIds`, `Graph`, and `OutputId`. |
[`FPuzzleConditionNode`](limen-modular-puzzles-api-fpuzzle-condition-node.md) | One boolean node in the graph. |
`EPuzzleOp` | Operator of a node. |
[`FTimerGateState`](limen-modular-puzzles-api-ftimer-gate-state.md) | Per-node runtime timing data for timer gates. |

The elements do not know about the controller. The only link is the identifier and the engine's `OnComponentActivated` and `OnComponentDeactivated` delegates, so several controllers can read the same element.

### Ownership

 Data | Held by |
:--- | :--- |
Definition | `UPROPERTY` `PuzzleDefinition`, plus a `TStrongObjectPtr` while playing on authority. |
Bound elements | Array of weak pointers. The controller does not keep elements alive. |
Node results | `CachedStateValues`, valid for one evaluation pass. |
Gate state | `TimerStates`, keyed by node identifier. |
Pending gate timers | `TimerHandles`, one world timer per timer-gate node. |
Solved flag | Private replicated `bSolved`. |

### Definition Asset

 Property | Meaning |
:--- | :--- |
`PuzzleElementIds` | Identifiers of the elements the controller binds. An element not listed here is ignored, even if the graph names it. |
`Graph` | Array of `FPuzzleConditionNode`. |
`OutputId` | Identifier whose value is the solved state. It can name a node or an element. |

### Node Fields

 Field | Default | Used By | Meaning |
:--- | :--- | :--- | :--- |
`NodeId` | None | All | Name that other nodes, `OutputId`, and `ResetTimerGate` refer to. |
`InputIDs` | Empty | All | Element or node identifiers. |
`Operator` | `And` | All | How inputs are combined. |
`Threshold` | `0` | `AtLeast` | Required number of true inputs. |
`Duration` | `1.0` | `TimerGate` | Seconds all inputs must stay true. |
`bLatch` | `false` | `TimerGate` | Keep the output true after it first fires, until reset. |
`Cooldown` | `0.0` | `TimerGate`, non-latching | Minimum seconds between two false-to-true transitions of the output. |

### Operators

 Operator | True When | With No Inputs |
:--- | :--- | :--- |
`And` | All inputs are true. | **True** |
`Or` | At least one input is true. | False |
`Xor` | An odd number of inputs are true. | False |
`AtLeast` | At least `Threshold` inputs are true. | True if `Threshold` is 0 or less |
`TimerGate` | All inputs are true and the timing rules pass. | Treated as all inputs true |

`AtLeast` with the default `Threshold` of 0 is always true. There is no `Not` operator. For two or more inputs, `Xor` means "odd count", not "exactly one".

## Lifecycle & Data Flow

### Initialization

1. The constructor disables ticking and calls `SetIsReplicatedByDefault(true)`.
2. `BeginPlay()` calls `Super::BeginPlay()` and continues only if the owner has authority and `PuzzleDefinition` is set.
3. `BindElements()` iterates every actor in the world, collects all `ULimenPuzzleElementComponent`s, and binds each one whose identifier is in `PuzzleElementIds`.
4. `Recompute()` evaluates the graph once. Elements that were activated before this point count. If the result is true, `OnPuzzleStateChanged` fires during `BeginPlay()`. Timer gates whose inputs are already true start counting.

Binding happens **once**. Elements spawned, added, streamed in, or renamed to a listed identifier afterwards are never bound.

### Runtime Execution

An element change drives an evaluation pass:

1. Server code calls `Activate()`, `Deactivate()`, or `SetActive()` on an element.
2. The engine broadcasts the component's activation delegate, and the controller calls `AnyPuzzleElementChanged()`.
3. `Recompute()` clears the cache and evaluates `OutputId`.
4. If the result differs from `bSolved`, the controller stores it, marks the property dirty, and calls `OnRep_PuzzleState()`, which broadcasts `OnPuzzleStateChanged(bSolved)`.
5. `OnPuzzleElementUpdated(this)` is broadcast, whether or not the solved state changed.

On a state change, `OnPuzzleStateChanged` therefore fires **before** `OnPuzzleElementUpdated`.

Two other things start a pass: an expired timer-gate timer, and `ResetTimerGate()`. Both call `Recompute()` directly, so they can fire `OnPuzzleStateChanged` but never `OnPuzzleElementUpdated`, and they do not go through an `AnyPuzzleElementChanged()` override.

### Identifier Resolution

`EvalElementOrNode` resolves an identifier in this order:

1. The first valid bound element with that identifier. The value is `IsActive()`.
2. Otherwise, the first node in `Graph` with that `NodeId`.
3. Otherwise, `false`.

Results are memoized for the pass, so a node shared by several parents is evaluated once. Every input of a reachable node is evaluated; there is no short-circuiting. Nodes not reachable from `OutputId` are never evaluated, so their timer gates never start.

Before evaluating an identifier, `EvalCached` stores `false` as a placeholder. In a cyclic graph, the edge that closes the loop therefore reads `false` instead of recursing.

### Timer Gates

A gate's rules are checked during an evaluation pass. When a gate still needs time, it schedules a one-shot world timer for the remaining `Duration` (or cooldown), and that timer runs the next pass. No ticking or polling is needed. A new schedule replaces the node's pending timer, and the timer is cancelled when the gate fires or its inputs turn false.

 Mode | Behavior |
:--- | :--- |
Latching (`bLatch`) | Once all inputs have been true for `Duration` seconds, the output latches to true and inputs are ignored until the gate is reset. If an input turns false before latching, the elapsed time is discarded. `Cooldown` is not used. |
Holding | The output turns true once all inputs have been true for `Duration` seconds, and stays true while they remain true. Any false input turns it off and discards the elapsed time. |

`Cooldown` applies only to the false-to-true transition of a holding gate. It is measured from the last time the output **turned** true, not from when it turned off. A gate that is ready but still cooling down outputs false and schedules a pass for the rest of the cooldown.

A `Duration` of 0 fires on the triggering pass, so a latching gate with `Duration` 0 works as a "remember once true" `And`.

Gates use world time (`GetTimeSeconds()`) and the world timer manager, so pause stops them and time dilation scales them.

### Resetting a Gate

`ResetTimerGate(NodeId)` is `BlueprintCallable` and does nothing without authority. It clears the gate's elapsed time, cooldown time, latch, and active output, cancels its timer, and runs a pass immediately.

If the inputs are still true, the gate starts counting `Duration` again from that moment. With `Duration` 0 it fires again in the same pass.

### Completion Fraction

`GetCompletionNormalized()` returns the number of active bound elements divided by the number of valid bound elements, from 0 to 1. It returns 0 without a definition or bound elements.

- The header comment says "zero or one", but intermediate fractions are returned.
- It ignores the graph. With an `Or` output it can be 0.5 while the puzzle is solved, and with a timer gate it can be 1.0 before the puzzle is solved.
- Listed identifiers with no element in the world are not counted, so it can be 1.0 while the puzzle is unsolved.
- Every component is counted, including duplicates of an identifier and elements the graph does not use.

### Replication

 Aspect | Behavior |
:--- | :--- |
Evaluation | Authority only. |
Component replication | Enabled by default. The owning actor must also replicate. |
Replicated data | `bSolved` only, push-model, with `COND_None` and `REPNOTIFY_OnChanged`. |
Client events | `OnPuzzleStateChanged` through `OnRep_PuzzleState()`. `OnPuzzleElementUpdated` does not fire. |
Client queries | `GetCompletionNormalized()` always returns 0. |

Element active states and gate timing are not replicated by the controller. Replicate any lever visuals in your own actors.

### Teardown

`EndPlay()` removes the element delegates, clears bound elements and cached values, cancels all gate timers, discards gate state, sets `bSolved` to `false` without broadcasting, and releases the definition. Nothing is saved; after a level reload, the state is computed again from the elements, and latches start unlatched.

## Decoupling & Extension Points

 Hook | Kind | Purpose |
:--- | :--- | :--- |
`OnPuzzleStateChanged` | `BlueprintAssignable` delegate | React to solved and unsolved. |
`OnPuzzleElementUpdated` | `BlueprintAssignable` delegate | Update progress feedback on the server. |
`GetCompletionNormalized` | `BlueprintCallable` | Read progress on the server. |
`ResetTimerGate` | `BlueprintCallable` | Restart a latched or timed node on the server. |
`OnRep_PuzzleState` | Protected `virtual` | Run code on every solved-state change, on server and clients. Call `Super` to keep the broadcast. |
`AnyPuzzleElementChanged` | Protected `virtual` | Add work around an element-driven recomputation, or call it to force one on authority. Call `Super`. |
`SetElementId` | `BlueprintCallable` | Name a runtime element before the controller binds it. |

The evaluator itself (`Recompute`, `EvalElementOrNode`, `TimerGate`) is private, so operators cannot be added from outside the module.

There is no public getter for the solved state, and `bSolved` is private. Bind to `OnPuzzleStateChanged` before the controller evaluates and keep your own copy.

## Limitations & Edge Cases

- **Cycles give order-dependent results.** A cyclic graph does not crash, but it is not reported either. Values computed while a loop is open are memoized with the placeholder `false`, so the result depends on where traversal enters the loop.
- **Destroyed elements do not trigger evaluation.** The solved state stays as it was until the next pass. On that pass, the missing identifier resolves to false unless another element or node has the same name.
- **Duplicate identifiers.** All matching elements are bound and counted, but the graph reads only the first one found. Actor iteration order decides which.
- **Name collisions.** An element identifier takes precedence over a node with the same name.
- **`None` identifiers.** New elements default to `None`. A `None` entry in `PuzzleElementIds` binds all unnamed elements.
- **Auto Activate is forbidden.** Elements disable `bAutoActivate` and assert `check(!bAutoActivate)` in `BeginPlay()`.
- **Invalid references are silent.** Misspelled identifiers evaluate to false without a log message, and there is no asset validation.
- **Game thread only.** The controller has no synchronization.
- **Cost.** Each pass searches the element array and the node array linearly for every newly evaluated identifier, so cost grows faster than linearly with puzzle size.

## Related

* [Quick Start: Puzzle Evaluation](limen-modular-puzzles-quickstart-puzzle-evaluation.md)
* [Module Overview](limen-modular-puzzles-overview.md)
