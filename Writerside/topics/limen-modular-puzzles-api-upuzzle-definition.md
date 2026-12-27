# UPuzzleDefinition

 | |
 :--- | :--- |
 **Module** | `LimenModularPuzzles` |
 **Header** | `#include "DataAssets/LimenPuzzleDefinition.h"` |
 **Inherits** | `UDataAsset` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`UPuzzleDefinition` is the editor-authored data asset that describes one puzzle's inputs and boolean evaluation graph. A `ULimenPuzzleController` reads its element IDs, graph nodes, and output ID during authoritative `BeginPlay`, then uses the output node's value as the solved state. Keeping the definition separate from the controller lets designers configure different puzzles without changing evaluator code.

The asset is passive data: it does not validate graph structure, find components, or evaluate nodes itself. Ensure that each referenced element/node ID is intentional and that `OutputId` names a graph node that produces the desired final boolean.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `PuzzleElementIds` | `TArray<FName>` | Empty | `EditAnywhere` | Identifiers of puzzle element components expected by this definition. The controller searches the world for components whose IDs are present in this array. |
 `Graph` | `TArray<FPuzzleConditionNode>` | Empty | `EditAnywhere` | Condition nodes evaluated by the controller. Each node has an ID, input IDs, an operator, and any operator-specific settings. |
 `OutputId` | `FName` | `NAME_None` | `EditAnywhere` | ID passed to graph evaluation as the puzzle result. The constructor explicitly initializes it to `NAME_None`; a useful definition must set it to an output node ID. |

## Functions

### `UPuzzleDefinition`
```cpp
UPuzzleDefinition();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** A new data asset instance.
* **Behavior:** Initializes `OutputId` to `NAME_None`. The arrays use their empty default state; there is no additional validation or runtime implementation in the matching `.cpp` file.

## Lifecycle & Usage Notes

Create and configure the asset in the editor, then assign it to the controller's `PuzzleDefinition` property. The controller holds a strong reference only on authority after `BeginPlay`; it binds matching elements and computes the output at startup. Input references that do not resolve to an element or graph node evaluate as false in the controller.

The source does not validate duplicate IDs, missing output nodes, or cycles. A recursive graph reference reads false at its back-edge because the controller memoizes false before descending, but cyclic graphs do not have a defined fixed-point result; keep the authored graph acyclic and ensure each node ID and input reference is correct.

## Related
* [Puzzle Evaluation](limen-modular-puzzles-system-puzzle-evaluation.md)
* [Quick Start: Puzzle Evaluation](limen-modular-puzzles-quickstart-puzzle-evaluation.md)
* [`ULimenPuzzleController` API Reference](limen-modular-puzzles-api-ulimen-puzzle-controller.md)
* [`FPuzzleConditionNode` API Reference](limen-modular-puzzles-api-fpuzzle-condition-node.md)