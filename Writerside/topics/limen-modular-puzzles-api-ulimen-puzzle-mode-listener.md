# ULimenPuzzleModeListener

 | |
 :--- | :--- |
 **Module** | `LimenModularPuzzles` |
 **Header** | `#include "Components/LimenPuzzleModeListener.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenPuzzleModeListener` stores a boolean puzzle-mode state and an optional weak reference to the puzzle actor associated with that state. It provides a small notification boundary for other game code that needs to change input, camera, or UI behavior while an actor is using a puzzle. It is independent of the graph evaluator and does not discover a puzzle, manage player input, or own the associated actor.

Place it on the actor whose puzzle-mode transitions should be observed. Call `SetPuzzleMode` to publish a transition, bind to `OnPuzzleModeChanged`, and query the stored state with `IsPuzzleModeActive`.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnPuzzleModeChanged` | `FPuzzleModeStateDelegate` | Empty delegate | `BlueprintAssignable` | Dynamic multicast event carrying the requested active state and the actor argument when `SetPuzzleMode` accepts an update. |
 `bCurrentPuzzleMode` | `bool` | `false` | Private, non-reflected member | State returned by `IsPuzzleModeActive`. It changes only when the requested state or associated actor differs from the current state. |
 `CurrentPuzzleActor` | `TWeakObjectPtr<AActor>` | Unset | Private, non-reflected member | Weak reference associated with the current state. Cleared and then assigned the supplied actor for active mode, or left null for inactive mode. It does not keep the actor alive. |

## Functions

### `ULimenPuzzleModeListener`
```cpp
ULimenPuzzleModeListener();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Disables component ticking and initializes the current mode to inactive. The associated actor pointer is default-initialized as empty.

### `SetPuzzleMode`
```cpp
void SetPuzzleMode(const bool bPuzzleMode, AActor* PuzzleActor = nullptr);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:**
  * `bPuzzleMode` — State to store and broadcast if the call is accepted.
  * `PuzzleActor` — Must be a valid actor when `bPuzzleMode` is true. When false, it is not stored, but the original argument is still passed as the event payload if the state changes.
* **Returns:** None.
* **Behavior:** If active mode is requested with an invalid actor, logs a `LogTemp` warning and leaves the current state unchanged. Otherwise, it derives the stored actor as `PuzzleActor` for active mode or `nullptr` for inactive mode. If both the requested boolean and derived actor match the current state, it returns without broadcasting. When a change is needed, it removes the end-play binding from the previous actor if still valid, updates the boolean and weak actor reference, binds to the new actor's `OnEndPlay` event if active, then broadcasts `OnPuzzleModeChanged` with the requested boolean and the original `PuzzleActor` argument.

### `IsPuzzleModeActive`
```cpp
bool IsPuzzleModeActive() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** None.
* **Returns:** The stored `bCurrentPuzzleMode` value.
* **Behavior:** Returns the boolean state without checking the weak actor pointer. The listener separately leaves mode when the associated actor's end-play callback arrives.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnPuzzleModeChanged` | `FPuzzleModeStateDelegate(const bool bPuzzleModeActive, AActor* PuzzleActor)` | After `SetPuzzleMode` updates state and its stored actor; it does not fire for an invalid active request or when the requested state and derived stored actor are unchanged. The event receives the original `PuzzleActor` argument, including for a changed inactive request. |

## Lifecycle & Usage Notes

The listener is inactive at construction, has no tick, and does not replicate its state. A valid non-null actor is required when entering mode; the actor is held weakly rather than owned. The listener binds to that actor's `OnEndPlay` event and calls `SetPuzzleMode(false)` if the ending actor is still its current associated actor, which clears mode and broadcasts the exit event.

When calling `SetPuzzleMode(false, SomeActor)` while active, the listener stores no actor but includes `SomeActor` in the broadcast payload if a change occurs. A repeated inactive request does not broadcast because its derived stored actor remains null.

## Related
* [Puzzle Mode](limen-modular-puzzles-system-puzzle-mode.md)
* [Quick Start: Puzzle Mode](limen-modular-puzzles-quickstart-puzzle-mode.md)
* [Module Overview](limen-modular-puzzles-overview.md)