# FSavedMove_Limen

 | |
 :--- | :--- |
 **Module** | `LimenLocomotion` |
 **Header** | `#include "Components/LimenMovementComponent.h"` |
 **Inherits** | `FSavedMove_Character` |
 **Reflection** | Plain C++ saved-move class |

## Purpose & Role

`FSavedMove_Limen` extends Unreal's character saved move with the walk modifier that was active for a predicted move. It is allocated by `FNetworkPredictionData_Client_Limen`, records/restores the component mode around prediction and replay, and maps sprint/slow-walk to compressed custom flag bits. This keeps local predicted movement state consistent with the server's `UpdateFromCompressedFlags` handling.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `WalkModifier` | `ULimenMovementComponent::EWalkModifier` (aliased as `EWalkModifier`) | `None` | Public C++ member | The mode captured for this move. `Clear` resets it; `SetMoveFor` captures the character component's current value. |

## Functions

### `FSavedMove_Limen`
```cpp
FSavedMove_Limen();
```
* **Specifiers:** C++ only.
* **Behavior:** Initializes `WalkModifier` to `EWalkModifier::None`.

### `Clear`
```cpp
virtual void Clear() override;
```
* **Specifiers:** C++ override.
* **Behavior:** Clears inherited saved-move state, then resets `WalkModifier` to `None`.

### `GetCompressedFlags`
```cpp
virtual uint8 GetCompressedFlags() const override;
```
* **Specifiers:** C++ override.
* **Returns:** Base compressed flags with `FLAG_Custom_0` set for sprint, `FLAG_Custom_1` set for slow walk, and neither added for none.
* **Behavior:** Preserves the flags returned by `FSavedMove_Character` and adds the one custom bit matching this move's mode.

### `SetMoveFor`
```cpp
virtual void SetMoveFor(ACharacter* C, const float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `C` — character whose move is being saved; remaining parameters are forwarded to the base implementation.
* **Behavior:** Saves base move data, then casts the character's movement component to `ULimenMovementComponent`; if successful, copies its current walk modifier. If the cast fails, the current field value is retained.

### `PrepMoveFor`
```cpp
virtual void PrepMoveFor(ACharacter* C) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `C` — character to prepare for replay.
* **Behavior:** Prepares inherited move state, then if the movement component is `ULimenMovementComponent`, restores this move's modifier with `SetWalkModifier`.

### `CanCombineWith`
```cpp
virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const override;
```
* **Specifiers:** C++ override.
* **Parameters:** `NewMove` — candidate move; other arguments are passed to the base compatibility check.
* **Returns:** False if the base class disallows combining; otherwise true only when the candidate's `WalkModifier` equals this move's.
* **Behavior:** After the base accepts the move, statically casts it to `FSavedMove_Limen`; the prediction-data factory supplies that saved-move type.

## Lifecycle & Usage Notes

This helper is normally managed by Unreal's prediction pipeline rather than constructed by gameplay code. `ULimenMovementComponent::GetPredictionData_Client` selects the matching allocator; use that component as the character movement class for these save/restore hooks to participate.

## Related
* [Movement System](limen-locomotion-system-movement.md)
* [Movement Quick Start](limen-locomotion-quickstart-movement.md)
* [Movement Component](limen-locomotion-api-ulimen-movement-component.md)
* [Client Prediction Data](limen-locomotion-api-fnetwork-prediction-data-client-limen.md)