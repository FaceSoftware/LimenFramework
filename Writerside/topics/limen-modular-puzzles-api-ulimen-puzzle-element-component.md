# ULimenPuzzleElementComponent

 | |
 :--- | :--- |
 **Module** | `LimenModularPuzzles` |
 **Header** | `#include "Components/LimenPuzzleElementComponent.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenPuzzleElementComponent` marks a component as an identifiable input to the puzzle evaluation system. A `ULimenPuzzleController` discovers these components at play start and matches their `ElementId` values against the IDs configured in its `UPuzzleDefinition`. The controller then reads the component's active state and observes its activation/deactivation delegates.

Add one to each actor component that should function as a puzzle input. The component does not implement puzzle-specific activation logic; callers activate or deactivate it through the inherited `UActorComponent` behavior. Its identifier is only the link between the in-world element and the data asset's graph.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ElementId` | `FName` | `NAME_None` | `EditAnywhere, BlueprintReadOnly` | ID used by the definition graph and controller to identify this element. The constructor sets it to `NAME_None`; set a distinct value for each input referenced by a definition. |

## Functions

### `ULimenPuzzleElementComponent`
```cpp
ULimenPuzzleElementComponent();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Disables component ticking, disables automatic activation, and initializes `ElementId` to `NAME_None`.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the superclass and checks that automatic activation is disabled. The `check(!bAutoActivate)` is a runtime assertion in check-enabled builds.

### `GetElementId`
```cpp
const FName& GetElementId() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** None.
* **Returns:** A const reference to `ElementId`.
* **Behavior:** Returns the identifier without modifying it.

### `SetElementId`
```cpp
void SetElementId(const FName& NewId);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** `NewId` — The ID to assign; the implementation performs no validation.
* **Returns:** None.
* **Behavior:** Replaces `ElementId` without validation or notification. A controller does not repeat its startup discovery, so this call does not add or remove the component from a controller's bound-element list; subsequent graph evaluation reads the component's current ID.

## Lifecycle & Usage Notes

Set `ElementId` in the component defaults or before the controller's `BeginPlay` discovery so the controller can bind it using `PuzzleElementIds`. Do not configure automatic activation: the component's own `BeginPlay` asserts that `bAutoActivate` is false. Use explicit activation/deactivation so the controller's component delegates can trigger graph recomputation.

```cpp
PuzzleElement->SetElementId(TEXT("PressurePlate"));
PuzzleElement->Activate(true);
```

The ID used here must be present in the controller's definition if the graph should read this element. The component has no independent teardown or tick behavior.

## Related
* [Puzzle Evaluation](limen-modular-puzzles-system-puzzle-evaluation.md)
* [Quick Start: Puzzle Evaluation](limen-modular-puzzles-quickstart-puzzle-evaluation.md)
* [`ULimenPuzzleController` API Reference](limen-modular-puzzles-api-ulimen-puzzle-controller.md)
* [`UPuzzleDefinition` API Reference](limen-modular-puzzles-api-upuzzle-definition.md)