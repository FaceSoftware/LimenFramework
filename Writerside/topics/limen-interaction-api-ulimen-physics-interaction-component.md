# ULimenPhysicsInteractionComponent

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/Interaction/LimenPhysicsInteractionComponent.h"` |
 **Inherits** | [`ULimenInteractionComponent`](limen-interaction-api-ulimen-interaction-component.md) |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

This detector combines a view-direction trace with an engine `UPhysicsHandleComponent` to grab and move a physics-simulating interactable. It is intended for movable physics bodies rather than ordinary continuous interactions. A target must be an active `ULimenInteractableComponent`, allow physics interaction, simulate physics, and have a valid interaction pawn and controller before the handle grabs it.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `TraceChannel` | `TEnumAsByte<ECollisionChannel>` | `ECC_Visibility` | `UPROPERTY(EditAnywhere, Category="Interaction")` | Channel used by the single-object trace. |
 `HandleLinearStiffness` | `float` | `4000.f` | `UPROPERTY(EditAnywhere, Category="Interaction")` | Physics handle's linear stiffness. |
 `HandleLinearDamping` | `float` | `200.f` | `UPROPERTY(EditAnywhere, Category="Interaction")` | Physics handle's linear damping. |
 `HandleAngularStiffness` | `float` | `1500.f` | `UPROPERTY(EditAnywhere, Category="Interaction")` | Physics handle's angular stiffness. |
 `HandleAngularDamping` | `float` | `100.f` | `UPROPERTY(EditAnywhere, Category="Interaction")` | Physics handle's angular damping. |
 `ThrowImpulseStrength` | `float` | `1200.f` | `UPROPERTY(EditAnywhere, Category="Interaction")` | Exposed impulse-strength setting. The current component implementation never reads this value and does not apply a throw impulse when stopping. |
 `InterpolationSpeed` | `float` | `50.f` | `UPROPERTY(EditAnywhere, Category="Interaction")` | Physics handle interpolation speed. |

## Functions

### `ULimenPhysicsInteractionComponent`
```cpp
ULimenPhysicsInteractionComponent();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** A detector with its physics defaults.
* **Behavior:** Sets the visibility trace channel, handle stiffness/damping/interpolation settings, throw-strength setting, and zero grab location/rotation.

### `EndPlay`
```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** Override
* **Parameters:** `EndPlayReason` — Unreal end-play reason.
* **Returns:** Nothing.
* **Behavior:** Calls the base end-play implementation, then releases and destroys the physics handle if it is valid.

### `SetupInteraction`
```cpp
virtual void SetupInteraction() override;
```
* **Specifiers:** Protected override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the base hook; with a valid owner and world, creates/registers a `UPhysicsHandleComponent`, copies the configured tuning values, enables soft linear and angular constraints, ignores the owner in the trace and configures blocking collision responses.

### `UpdateInteraction`
```cpp
virtual void UpdateInteraction(const float DeltaTime) override;
```
* **Specifiers:** Protected override
* **Parameters:** `DeltaTime` — Debug drawing duration.
* **Returns:** Nothing.
* **Behavior:** Clears the detected target. If the physics handle currently holds a valid active primitive component, it makes that component the current interactable (if it casts to one) and moves the handle target to the interaction pawn's eye location plus view direction times the original grab distance. Otherwise it traces from the owner eye view to `GetInteractionRange()`, selects a valid active interactable hit, and optionally draws a debug sphere. A held component that is not an interactable can still be held by the handle but results in a null interaction target.

### `Interacted`
```cpp
virtual void Interacted(ULimenInteractableComponent* Component) override;
```
* **Specifiers:** Protected override
* **Parameters:** `Component` — Target to attempt to grab.
* **Returns:** Nothing.
* **Behavior:** If the component, handle, physics permission, simulation state, pawn or controller is unsuitable, delegates directly to the base interaction notification. Otherwise stores the component transform relative to the pawn's eyes, adds the component to ignored trace sources, grabs it at the point along the view direction matching the stored offset length, then calls the base hook to broadcast `OnInteract`.

### `InteractionStopped`
```cpp
virtual void InteractionStopped(ULimenInteractableComponent* Component) override;
```
* **Specifiers:** Protected override
* **Parameters:** `Component` — Previously active component; may be invalid.
* **Returns:** Nothing.
* **Behavior:** Calls the base stop hook, restores trace-ignore configuration to the owner, clears the current target and saved grab transform, and releases the physics handle if it exists.

## Lifecycle & Usage Notes

The handle is created in the inherited authority-only interaction setup and released on end play. The stored grab offset is used to preserve distance from the view while moving the body. Stopping releases the object; the implementation does not apply `ThrowImpulseStrength`.

<!-- BUG: ThrowImpulseStrength is initialized and editable but is never read; this component currently has no throw-impulse behavior. -->

## Related
* [Interaction Detection](limen-interaction-system-interaction-detection.md)
* [Interaction Detection Quick Start](limen-interaction-quickstart-interaction-detection.md)
* [ULimenInteractionComponent](limen-interaction-api-ulimen-interaction-component.md)