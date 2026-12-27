# FTimerGateState

 | |
 :--- | :--- |
 **Module** | `LimenModularPuzzles` |
 **Header** | `#include "Utils/PuzzleHelpers.h"` |
 **Inherits** | None (C++ struct) |
 **Reflection** | Plain C++ |

## Purpose & Role

`FTimerGateState` is the controller's runtime bookkeeping record for one timer-gate graph node. The controller stores instances in a map keyed by node ID to track the start of the continuous-true interval, the last true-output time, whether a latched gate fired, and whether a non-latched hold-mode output is currently active.

This is an implementation data type rather than designer-authored asset data: it is not reflected, serialized, or exposed to Blueprint. Game code normally configures timer behavior through `FPuzzleConditionNode` and does not construct or manage this state directly.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `TrueStartTime` | `float` | `-1.f` | Public C++ member | World time at which all inputs were first observed true; a negative value denotes that the continuous-true interval is inactive. |
 `LastOutputTime` | `float` | `-FLT_MAX` | Public C++ member | World time of the last non-latched true output; initialized far in the past so the initial hold-mode output is not blocked by cooldown. |
 `bLatched` | `bool` | `false` | Public C++ member | Records that a latched timer gate has fired. The controller returns true on subsequent evaluations while this remains set. |
 `bOutputActive` | `bool` | `false` | Public C++ member | Records whether a non-latched hold-mode gate has completed its duration and is currently returning true. It is cleared when the inputs cease to be all true or when the state is reset. |

## Lifecycle & Usage Notes

The controller creates or retrieves state lazily with `TimerStates.FindOrAdd(NodeId)`. It uses `TrueStartTime` to measure the duration, updates `LastOutputTime` when a non-latched gate turns true, and uses `bOutputActive` to keep that output true while the all-true condition remains. In latch mode it sets `bLatched` after the duration and continues returning true until the public `ULimenPuzzleController::ResetTimerGate` method clears the state. That method resets all four fields when an entry exists, cancels the node's pending timer, and recomputes the puzzle.

The struct has no methods or reflection metadata. Its values are tied to the controller's world-time evaluation; pending one-shot reevaluations are represented separately by timer handles. The controller clears the state map and pending handles when it ends play.

## Related
* [Puzzle Evaluation](limen-modular-puzzles-system-puzzle-evaluation.md)
* [`ULimenPuzzleController` API Reference](limen-modular-puzzles-api-ulimen-puzzle-controller.md)
* [`FPuzzleConditionNode` API Reference](limen-modular-puzzles-api-fpuzzle-condition-node.md)