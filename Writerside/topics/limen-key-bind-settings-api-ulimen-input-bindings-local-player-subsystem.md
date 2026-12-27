# ULimenInputBindingsLocalPlayerSubsystem

 | |
 :--- | :--- |
 **Module** | `LimenKeyBindSettings` |
 **Header** | `#include "Subsystems/LimenInputBindingsLocalPlayerSubsystem.h"` |
 **Inherits** | `ULocalPlayerSubsystem` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This local-player subsystem adds the configured player-controller and pawn mapping contexts to that player's `UEnhancedInputLocalPlayerSubsystem`. It follows player-controller and possession changes, removes the prior pawn context, adds the new pawn context, and requests input mapping rebuilds when key-bind settings are applied.

The key-bind subsystem owns and resolves the runtime context copies; this subsystem applies those copies to the local player. Player-controller contexts use priority `1`, while pawn contexts use priority `0` by default.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `PawnMappingContextPriority` | `int32` | `0` | Protected C++ member | Priority assigned to pawn mapping contexts. |
 `PlayerControllerMappingContextPriority` | `int32` | `1` | Protected C++ member | Priority assigned to player-controller mapping contexts. |

## Functions

### `ULimenInputBindingsLocalPlayerSubsystem`
```cpp
ULimenInputBindingsLocalPlayerSubsystem();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets pawn context priority to `0` and player-controller context priority to `1`.

### `PlayerControllerChanged`
```cpp
virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;
```
* **Specifiers:** `ULocalPlayerSubsystem` override
* **Parameters:** `NewPlayerController` — Controller now associated with the local player; may be null during disassociation.
* **Returns:** Nothing.
* **Behavior:** Calls the parent, moves the stored current controller to the old slot, then stores the new controller. When the new controller is null or changed, it removes the old controller's possession delegate, removes its applied controller mapping context if present, resets that context pointer, and calls `NewPawnNotify(nullptr)` when the controller is null. It then attempts to update bindings for the current controller.

### `AddPawnMappingContext`
```cpp
void AddPawnMappingContext();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Returns if the local player has no controller, Enhanced Input subsystem, key-bind subsystem, or configured context for the current pawn. Otherwise adds the pawn context at `PawnMappingContextPriority`.

### `RemovePawnMappingContext`
```cpp
void RemovePawnMappingContext();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Performs the same prerequisite checks as `AddPawnMappingContext`, resolves the context from the controller's current pawn, and removes it when found.

## Lifecycle & Usage Notes

When a controller gets a player mapping context, `UpdateControllerBindings` adds it at controller priority, notifies the input rebuild path for each mapping, and subscribes this subsystem to `OnKeyBindUpdate` if not already bound. On a controller change it subscribes to possession changes and immediately processes the controller's current pawn. Pawn updates remove the context for the previously stored pawn, add the new pawn's context, request rebuilds for its mappings, and update `CurrentPawn`.

`InputBindUpdated` ignores the mapping value itself and requests `RebuildWithFlush` with options that defer the rebuild, suppress user-settings notification, and do not ignore pressed keys until release. Invalid/null old pawns can prevent resolving the previous context for removal; the current code only removes a pawn context when lookup succeeds.

## Related
* [Input Mapping Contexts System](limen-key-bind-settings-system-mapping-contexts.md)
* [Input Mapping Contexts Quick Start](limen-key-bind-settings-quickstart-mapping-contexts.md)
* [`ULimenKeyBindSubsystem` API Reference](limen-key-bind-settings-api-ulimen-key-bind-subsystem.md)