# ULimenLineTraceInteractionComponent

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/Interaction/LimenLineTraceInteractionComponent.h"` |
 **Inherits** | [`ULimenInteractionComponent`](limen-interaction-api-ulimen-interaction-component.md) |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

This detector finds the first active `ULimenInteractableComponent` hit by a sphere sweep along its owner's view direction. It is the camera/view-oriented alternative to proximity selection and physics-body grabbing. The base interaction component owns hover and session handling; this class only configures and updates the trace query.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `InteractionCollisionChannel` | `TEnumAsByte<ECollisionChannel>` | `ECC_EngineTraceChannel1` | `UPROPERTY(EditAnywhere, Category="Limen")` | Collision channel queried by the sweep. Retrieve it through `GetTraceChannel()`. |
 `LineTraceRadius` | `float` | `0.f` | `UPROPERTY(EditAnywhere, Category="Limen")` | Sphere radius for the swept trace; zero produces a line-like query. |

## Functions

### `ULimenLineTraceInteractionComponent`
```cpp
explicit ULimenLineTraceInteractionComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor
* **Parameters:** `ObjectInitializer` — Unreal object initializer.
* **Returns:** A configured detector.
* **Behavior:** Sets the channel to `ECC_EngineTraceChannel1`, radius to zero and reserves capacity for 32 results.

### `GetTraceChannel`
```cpp
ECollisionChannel GetTraceChannel() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The configured interaction collision channel.
* **Behavior:** Returns `InteractionCollisionChannel` without modifying it.

### `SetupInteraction`
```cpp
virtual void SetupInteraction() override;
```
* **Specifiers:** Protected override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Returns early without a valid owner/world. Otherwise adds the owner to the reusable query's ignored actors and configures a non-complex query that considers both blocking and touch responses.

### `UpdateInteraction`
```cpp
virtual void UpdateInteraction(const float DeltaTime) override final;
```
* **Specifiers:** Protected final override
* **Parameters:** `DeltaTime` — Used as the debug-draw lifetime when editor debug mode is enabled.
* **Returns:** Nothing.
* **Behavior:** Clears the current target, requires a world and valid owner view point, then performs a multi-sweep along the view range. It selects the first hit whose component is a valid, active interactable with a valid, non-destroying owner. When editor debug mode is enabled it draws the view line and a sphere at the hit point or trace end.

## Lifecycle & Usage Notes

`SetupInteraction()` is invoked from the base component's authoritative `BeginPlay`. The sweep does not itself enforce the interactable's physics-interaction flag. Collision filtering and the channel configured on this component determine which components can be hit; ensure target interactable collision responds to that query.

## Related
* [Interaction Detection](limen-interaction-system-interaction-detection.md)
* [Interaction Detection Quick Start](limen-interaction-quickstart-interaction-detection.md)
* [ULimenInteractionComponent](limen-interaction-api-ulimen-interaction-component.md)