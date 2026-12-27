# ULimenPuzzleController

 | |
 :--- | :--- |
 **Module** | `LimenModularPuzzles` |
 **Header** | `#include "Components/LimenPuzzleController.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenPuzzleController` evaluates a `UPuzzleDefinition` against puzzle element components in the world. The definition identifies the elements and describes a graph of boolean operators whose selected output determines whether the puzzle is solved. The controller owns the runtime graph cache and timer-gate state, observes matching elements, and replicates the resulting solved state.

Place this component on an actor that will own the puzzle's solved state. It does not create puzzle elements, configure input, or provide presentation; those responsibilities remain with the owning game. Evaluation and element binding happen on authority, while the replicated `bSolved` value and its notification communicate the result to clients.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnPuzzleStateChanged` | `FPuzzleStateDelegate` | Empty delegate | `BlueprintAssignable` | Broadcast with the new solved value when the replicated state changes. The authority also invokes the rep-notify function after locally changing the state. |
 `OnPuzzleElementUpdated` | `FPuzzleDelegate` | Empty delegate | `BlueprintAssignable` | Broadcast with this controller after a bound element causes a graph recomputation, whether or not the solved state changed. |
 `PuzzleDefinition` | `TObjectPtr<UPuzzleDefinition>` | `nullptr` unless assigned | `EditAnywhere, Category="Puzzle"` | Asset selected in the editor. On authority, the controller retains it in `PuzzleDefinitionPtr` during play, then uses its element IDs, graph, and output ID. |
 `bSolved` | `bool` | `false` | `ReplicatedUsing=OnRep_PuzzleState` | Private replicated result. It is registered without a condition and with rep-notify-on-change; `OnRep_PuzzleState` broadcasts the new value. |
 `CachedStateValues` | `TMap<FName, bool>` | Empty | Private, non-reflected | Memoizes evaluated element and graph-node values for one recomputation. Cleared before each top-level evaluation and at `EndPlay`. |
 `PuzzleDefinitionPtr` | `TStrongObjectPtr<UPuzzleDefinition>` | Unset | Private, non-reflected | Keeps the configured data asset strongly referenced during authoritative play. It is assigned in `BeginPlay` and reset in `EndPlay`. |
 `TimerStates` | `TMap<FName, FTimerGateState>` | Empty | Private, non-reflected | Holds elapsed-time, last-output, and latch values by timer-gate node ID. Cleared at `EndPlay`. |
 `TimerHandles` | `TMap<FName, FTimerHandle>` | Empty | Private, non-reflected | Stores one-shot world timer handles used to reevaluate timer-gate nodes. All pending handles are cleared at `EndPlay`. |
 `PuzzleElements` | `TArray<TWeakObjectPtr<ULimenPuzzleElementComponent>>` | Empty | Private, non-reflected | Weak references to matching world elements found at startup. Dead elements are skipped during evaluation and completion counting. |

## Functions

### `ULimenPuzzleController`
```cpp
ULimenPuzzleController();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Disables component ticking and enables replication by default. Puzzle recomputation is driven by element activation/deactivation and scheduled timer-gate reevaluations rather than a component tick.

### `GetLifetimeReplicatedProps`
```cpp
virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** C++ override
* **Parameters:** `OutLifetimeProps` — Unreal's list of lifetime replication properties.
* **Returns:** None.
* **Behavior:** Calls the superclass implementation and registers `bSolved` for replication with no replication condition, `REPNOTIFY_OnChanged`, and push-model replication enabled.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls `Super::BeginPlay()`. On authority only, stores a strong reference to `PuzzleDefinition`; if that reference is valid, discovers matching world elements, binds their activation/deactivation delegates, and performs an initial evaluation. Clients do not bind or evaluate the graph locally.

### `EndPlay`
```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** C++ override
* **Parameters:** `EndPlayReason` — Unreal's reason for ending play.
* **Returns:** None.
* **Behavior:** Removes both dynamic delegate bindings from each still-valid element, clears element references and evaluation/timer caches, sets `bSolved` to false without broadcasting that reset, releases the strong asset reference, and calls the superclass implementation.

### `GetCompletionNormalized`
```cpp
float GetCompletionNormalized() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** None.
* **Returns:** The number of valid bound puzzle elements that are active divided by the number of valid bound elements; returns `0.0f` when the definition is invalid or there are no bound/valid elements.
* **Behavior:** Counts only elements bound during authoritative startup that remain valid. This is an active-element fraction, not the evaluated graph's solved result.

### `ResetTimerGate`
```cpp
void ResetTimerGate(FName NodeId);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** `NodeId` — Identifier of the timer-gate graph node whose runtime state should be reset.
* **Returns:** None.
* **Behavior:** Does nothing unless the owner exists and has authority. On authority, resets that node's elapsed-time, last-output, latch, and active-output state if a state entry exists, clears its pending timer, and recomputes the puzzle. It does not broadcast `OnPuzzleElementUpdated`.

### `OnRep_PuzzleState`
```cpp
virtual void OnRep_PuzzleState();
```
* **Specifiers:** `UFUNCTION()`; protected virtual function
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Broadcasts `OnPuzzleStateChanged` with the current `bSolved` value. `Recompute` calls it on authority when the evaluated output changes; Unreal also invokes it for the replicated property on clients.

### `AnyPuzzleElementChanged`
```cpp
virtual void AnyPuzzleElementChanged();
```
* **Specifiers:** `UFUNCTION()`; protected virtual function
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Recomputes the output, then broadcasts `OnPuzzleElementUpdated` with this controller. The element-updated notification fires even if recomputation leaves the solved state unchanged.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnPuzzleStateChanged` | `FPuzzleStateDelegate(bool bIsSolved)` | When `OnRep_PuzzleState` runs: after an authoritative recomputation changes `bSolved`, and when a changed replicated value is received. |
 `OnPuzzleElementUpdated` | `FPuzzleDelegate(ULimenPuzzleController* Component)` | After `AnyPuzzleElementChanged` recomputes in response to a bound element activation or deactivation. |

## Lifecycle & Usage Notes

On authority, `BeginPlay` searches actors in the controller's world for `ULimenPuzzleElementComponent` instances whose IDs occur in `PuzzleDefinition->PuzzleElementIds`; it binds each match with unique dynamic activation/deactivation bindings, then performs an initial evaluation. An element event clears the per-pass memoization and evaluates `OutputId`. `bSolved` changes and broadcasts only when that output differs from its previous value. The graph supports `And`, `Or`, odd-parity `Xor`, `AtLeast`, and `TimerGate` nodes. Element IDs are resolved before node IDs, and a matching element lookup returns the first valid bound element with that ID.

Missing input IDs and missing graph nodes evaluate to false. Graph nodes are looked up by ID and their inputs are recursively evaluated with memoization. Before descending into a node, the controller caches false for its ID; a recursive back-edge therefore reads false instead of recursing indefinitely. Cyclic graphs do not have a separately defined fixed-point evaluation, so author acyclic graphs for predictable results. `GetCompletionNormalized` uses all still-valid bound elements, including elements not referenced by the output graph; because binding occurs only on authority, the client-side element list is not populated by this component.

Timer gates use world time and schedule one-shot calls to `Recompute` when a duration or cooldown boundary is reached; they do not require a component tick or another element event for those scheduled transitions. In latch mode, the gate remains true after firing until `ResetTimerGate` is called. In hold mode, it remains true while the inputs stay true after the duration has elapsed; `Cooldown` limits subsequent false-to-true transitions. An input change that makes a gate's inputs false clears its pending timer and active hold state. Timer-driven recomputation can change `bSolved`, but does not broadcast `OnPuzzleElementUpdated`, which is reserved for bound-element activation/deactivation events.

At `EndPlay`, the controller removes its bindings from valid elements, clears pending world timers and runtime caches, sets `bSolved` to false, marks that replicated property dirty, releases its strong definition reference, and calls the superclass. The reset itself does not call `OnRep_PuzzleState` or broadcast `OnPuzzleStateChanged`.

## Related
* [Puzzle Evaluation](limen-modular-puzzles-system-puzzle-evaluation.md)
* [Quick Start: Puzzle Evaluation](limen-modular-puzzles-quickstart-puzzle-evaluation.md)
* [`UPuzzleDefinition` API Reference](limen-modular-puzzles-api-upuzzle-definition.md)
* [`ULimenPuzzleElementComponent` API Reference](limen-modular-puzzles-api-ulimen-puzzle-element-component.md)
* [`FPuzzleConditionNode` API Reference](limen-modular-puzzles-api-fpuzzle-condition-node.md)
* [`FTimerGateState` API Reference](limen-modular-puzzles-api-ftimer-gate-state.md)