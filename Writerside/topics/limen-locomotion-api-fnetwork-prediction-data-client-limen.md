# FNetworkPredictionData_Client_Limen

 | |
 :--- | :--- |
 **Module** | `LimenLocomotion` |
 **Header** | `#include "Components/LimenMovementComponent.h"` |
 **Inherits** | `FNetworkPredictionData_Client_Character` |
 **Reflection** | Plain C++ prediction-data class |

## Purpose & Role

`FNetworkPredictionData_Client_Limen` connects Unreal's client character movement prediction allocator to `FSavedMove_Limen`. `ULimenMovementComponent::GetPredictionData_Client` lazily creates and caches this type so prediction uses saved moves that retain the walk modifier rather than the base saved-move type.

## Functions

### `FNetworkPredictionData_Client_Limen`
```cpp
explicit FNetworkPredictionData_Client_Limen(const UCharacterMovementComponent& ClientMovement);
```
* **Specifiers:** C++ only.
* **Parameters:** `ClientMovement` — forwarded to `FNetworkPredictionData_Client_Character` as the associated movement component.
* **Behavior:** Initializes the base client prediction data; the class adds no further stored state.

### `AllocateNewMove`
```cpp
virtual FSavedMovePtr AllocateNewMove() override;
```
* **Specifiers:** C++ override.
* **Returns:** A shared `FSavedMove_Limen` instance, converted to the base `FSavedMovePtr` type.
* **Behavior:** Ensures newly allocated prediction moves capture walk modifiers and supply their custom compressed flags.

## Lifecycle & Usage Notes

The movement component owns the cached instance through Unreal's prediction-data mechanism. Gameplay code should let `GetPredictionData_Client` and the movement prediction system manage allocation; it should not manually allocate saved moves.

## Related
* [Movement System](limen-locomotion-system-movement.md)
* [Movement Quick Start](limen-locomotion-quickstart-movement.md)
* [Movement Component](limen-locomotion-api-ulimen-movement-component.md)
* [Saved Move](limen-locomotion-api-fsaved-move-limen.md)