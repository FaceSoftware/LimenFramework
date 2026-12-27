# FPuzzleConditionNode

 | |
 :--- | :--- |
 **Module** | `LimenModularPuzzles` |
 **Header** | `#include "Utils/PuzzleHelpers.h"` |
 **Inherits** | None (C++ struct) |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FPuzzleConditionNode` is a data record for one operation in a `UPuzzleDefinition` boolean graph. It gives the node an ID that other nodes or the definition's output can reference, lists its inputs, and selects the operation to apply. The controller interprets the operation at evaluation time; the struct itself contains no evaluation methods or validation.

Use one node for each derived boolean condition, with inputs naming puzzle elements or other nodes. `EPuzzleOp` determines how inputs are combined. For `AtLeast`, set `Threshold`; for `TimerGate`, configure the duration and optional latch/cooldown behavior.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `NodeId` | `FName` | `NAME_None` | `EditAnywhere` | Identifier used to resolve references to this node. |
 `InputIDs` | `TArray<FName>` | Empty | `EditAnywhere` | IDs of input elements or graph nodes evaluated before this operation. |
 `Operator` | `EPuzzleOp` | `EPuzzleOp::And` | `EditAnywhere, Category="Node Logic"` | Operation applied to the input booleans. Supports all-true `And`, any-true `Or`, odd parity `Xor`, threshold `AtLeast`, and time-based `TimerGate`. |
 `Threshold` | `int32` | `0` | `EditAnywhere, Category="Node Logic", meta=(EditCondition="Operator==EPuzzleOp::AtLeast", EditConditionHides="true")` | Minimum count of true inputs for `AtLeast`; ignored by other operators. |
 `Duration` | `float` | `1.0f` seconds | `EditAnywhere, Category="Node Logic", meta=(EditCondition="Operator==EPuzzleOp::TimerGate", EditConditionHides="true", ClampMin="0.0")` | Continuous true-input time required for a timer gate to output true. The controller uses world time and checks the duration during graph recomputation. |
 `bLatch` | `bool` | `false` | `EditAnywhere, Category="Node Logic", meta=(EditCondition="Operator==EPuzzleOp::TimerGate", EditConditionHides="true")` | When enabled, timer-gate state remains true after first firing until its runtime state is reset. |
 `Cooldown` | `float` | `0.0f` seconds | `EditAnywhere, Category="Node Logic", meta=(EditCondition="Operator==EPuzzleOp::TimerGate", ClampMin="0.0", EditConditionHides="true")` | Minimum interval between true outputs for non-latched timer gates. |

## Lifecycle & Usage Notes

The node is stored as part of the definition's `Graph` array. The controller resolves IDs recursively, memoizes computed values for the current evaluation pass, and applies the operator semantics. A missing input identifier or missing referenced node evaluates as false. The graph evaluator caches false before descending into a node, so a cyclic back-edge reads false rather than recursing forever; cycles still have no defined fixed-point semantics. The struct defines no methods or source-side validation.

For `And`, an empty input list evaluates true (`AllOf` on no values); for `Or`, it evaluates false; `Xor` counts odd true inputs; and `AtLeast` compares the true-input count with `Threshold` (so threshold zero is true even with no true inputs). A timer gate considers all inputs true using the same all-of rule, measures continuous time from the first evaluation that observes them all true, and schedules a one-shot controller recomputation at the duration boundary. In non-latch mode, the output stays true while the inputs remain true after the duration; cooldown delays later false-to-true transitions. In latch mode, the output stays true after firing until the controller's `ResetTimerGate` method resets it. Input changes can cancel a pending timer when the gate's condition becomes false.

## Related
* [Puzzle Evaluation](limen-modular-puzzles-system-puzzle-evaluation.md)
* [Quick Start: Puzzle Evaluation](limen-modular-puzzles-quickstart-puzzle-evaluation.md)
* [`UPuzzleDefinition` API Reference](limen-modular-puzzles-api-upuzzle-definition.md)
* [`ULimenPuzzleController` API Reference](limen-modular-puzzles-api-ulimen-puzzle-controller.md)
* [`FTimerGateState` API Reference](limen-modular-puzzles-api-ftimer-gate-state.md)