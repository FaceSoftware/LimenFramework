# LimenModularPuzzles

 | |
:--- | :--- |
**Plugin** | `LimenCore` |
**Module** | `LimenModularPuzzles` |
**Type** | `Runtime` |
**Loading Phase** | `Default` |
**Public Dependencies** | `Core`, `CoreUObject`, `Engine`, `LimenCore` |
**Private Dependencies** | `NetCore`, `Slate`, `SlateCore` |

## Overview

`LimenModularPuzzles` provides two runtime building blocks for in-world puzzles:

- A data-driven puzzle evaluator. You tag components as puzzle elements, describe a boolean graph in a data asset, and a controller component on the server replicates whether the graph is solved.
- A puzzle mode listener. A small component that records whether something (usually a player) is currently "in" a puzzle and broadcasts enter and exit events.

The two systems do not reference each other. Use either one on its own, or combine them from your own code.

The module does not provide puzzle actors, input handling, camera control, UI, or save support. It declares no subsystems, developer settings, Gameplay Tags, log categories, or console commands. The module class, `FLimenModularPuzzlesModule`, has empty `StartupModule()` and `ShutdownModule()` implementations.

## Choosing a System

 Need | System |
:--- | :--- |
Combine the on/off state of levers, plates, or slots into one "solved" result | [Puzzle Evaluation](limen-modular-puzzles-system-puzzle-evaluation.md) |
Switch input, camera, or UI while a player is using a puzzle | [Puzzle Mode](limen-modular-puzzles-system-puzzle-mode.md) |

## Systems

- [Puzzle Evaluation](limen-modular-puzzles-system-puzzle-evaluation.md): `ULimenPuzzleController`, `ULimenPuzzleElementComponent`, `UPuzzleDefinition`
- [Puzzle Mode](limen-modular-puzzles-system-puzzle-mode.md): `ULimenPuzzleModeListener`

## Quick Start

- [Puzzle Evaluation](limen-modular-puzzles-quickstart-puzzle-evaluation.md)
- [Puzzle Mode](limen-modular-puzzles-quickstart-puzzle-mode.md)

## API Reference

These are the public types of the module. The enum and delegate declarations have no dedicated page and are listed here as supporting types.

 Type | Kind | Header |
:--- | :--- | :--- |
[`ULimenPuzzleController`](limen-modular-puzzles-api-ulimen-puzzle-controller.md) | Actor component | `Components/LimenPuzzleController.h` |
`FPuzzleStateDelegate` | Dynamic multicast delegate | `Components/LimenPuzzleController.h` |
`FPuzzleDelegate` | Dynamic multicast delegate | `Components/LimenPuzzleController.h` |
[`ULimenPuzzleElementComponent`](limen-modular-puzzles-api-ulimen-puzzle-element-component.md) | Actor component | `Components/LimenPuzzleElementComponent.h` |
[`ULimenPuzzleModeListener`](limen-modular-puzzles-api-ulimen-puzzle-mode-listener.md) | Actor component | `Components/LimenPuzzleModeListener.h` |
`FPuzzleModeStateDelegate` | Dynamic multicast delegate | `Components/LimenPuzzleModeListener.h` |
[`UPuzzleDefinition`](limen-modular-puzzles-api-upuzzle-definition.md) | Data asset | `DataAssets/LimenPuzzleDefinition.h` |
`EPuzzleOp` | Enum | `Utils/PuzzleHelpers.h` |
[`FPuzzleConditionNode`](limen-modular-puzzles-api-fpuzzle-condition-node.md) | Struct | `Utils/PuzzleHelpers.h` |
[`FTimerGateState`](limen-modular-puzzles-api-ftimer-gate-state.md) | Plain C++ struct | `Utils/PuzzleHelpers.h` |
[`FLimenModularPuzzlesModule`](limen-modular-puzzles-api-flimen-modular-puzzles-module.md) | Module interface | `LimenModularPuzzles.h` |

## Consuming the Module

```csharp
PublicDependencyModuleNames.AddRange(new string[]
{
    "Core", "CoreUObject", "Engine",
    "LimenModularPuzzles"
});
```

`NetCore` is used internally for push-model replication. `LimenCore`, `Slate`, and `SlateCore` are declared as dependencies, but the module's current source does not include headers from them.

## Automation Tests

`Private/Tests/LimenPuzzleTests.cpp` is compiled when `WITH_DEV_AUTOMATION_TESTS` is set. Each test builds an isolated game world.

 Test | Covers |
:--- | :--- |
`Limen.Puzzles.GraphProgress` | Nested graph evaluation, completion fraction, and one notification per solved-state change. |
`Limen.Puzzles.MultipleElementsAndUnusedInputs` | Several elements on one actor, elements the graph does not use, destroyed elements, and teardown. |
`LimenPerformance.Core.Puzzles.RecomputationScaling` | Recomputation cost for 16, 128, and 512 elements in wide and balanced graphs (performance filter). |

The tests do not cover timer gates, the `Xor` and `AtLeast` operators, cyclic graphs, replication, or puzzle mode.

## Related

* [LimenCore Plugin](limen-core-overview.md)
