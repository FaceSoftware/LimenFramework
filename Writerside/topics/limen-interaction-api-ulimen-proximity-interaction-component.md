# ULimenProximityInteractionComponent

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/Interaction/LimenProximityInteractionComponent.h"` |
 **Inherits** | [`ULimenInteractionComponent`](limen-interaction-api-ulimen-interaction-component.md) |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

This detector tracks interactable components overlapping a sphere attached to the owner's root and selects one of the eligible targets each tick. It is useful when selection should be based on nearby actors rather than a direct view trace. Its public query methods return a freshly filtered set rather than the raw overlap bookkeeping.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `bScanInteractionFromViewEnd` | `bool` | `false` (default object zero initialization) | `UPROPERTY(EditDefaultsOnly, Category="Interaction Component")` | When enabled, chooses the closest eligible interactable to the end of the owner's view-range segment; otherwise chooses the closest to its start. |

## Functions

### `GetAllInteractablesInRange`
```cpp
TSet<ULimenInteractableComponent*> GetAllInteractablesInRange() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Set of currently valid nearby interactable components.
* **Behavior:** Filters the tracked weak components for validity, active/registered state, query collision, valid non-destroying non-owner actor, and current distance within `InteractionRange`.

### `GetAllInteractableActorsInRange`
```cpp
TSet<AActor*> GetAllInteractableActorsInRange() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Unique owner actors for components returned by `GetAllInteractablesInRange()`.
* **Behavior:** Builds its result from the filtered component set, so an actor with multiple target components appears once.

### `BeginDestroy`
```cpp
virtual void BeginDestroy() override;
```
* **Specifiers:** Override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the base implementation and resets the strong pointer to the generated sphere component.

### `EndPlay`
```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** Override
* **Parameters:** `EndPlayReason` — Unreal end-play reason.
* **Returns:** Nothing.
* **Behavior:** Calls base end play, destroys and resets the sphere if valid, then empties tracked components and actors.

### `RestartInteraction`
```cpp
virtual void RestartInteraction() override;
```
* **Specifiers:** Override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls `SetupInteraction`, which recreates the sphere and scans the world for already-nearby eligible targets.

### `SetupInteraction`
```cpp
virtual void SetupInteraction() override;
```
* **Specifiers:** Protected override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Requires a valid owner, world and root component. Destroys an older sphere, creates a sphere attached at the root origin with the current interaction range, enables query-only overlap events with `OverlapAllDynamic`, binds begin/end overlap handlers, registers it, and performs an initial world scan.

### `UpdateInteraction`
```cpp
virtual void UpdateInteraction(const float DeltaTime) override;
```
* **Specifiers:** Protected override
* **Parameters:** `DeltaTime` — Debug draw lifetime.
* **Returns:** Nothing.
* **Behavior:** Clears the target; when owner/world/viewpoint are available, chooses the closest filtered interactable to either the view start or endpoint according to `bScanInteractionFromViewEnd`. Editor debug mode draws the configured-radius sphere at the owner's root location.

### `OnInteractionSphereBeginOverlap`
```cpp
virtual void OnInteractionSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
```
* **Specifiers:** Protected `UFUNCTION()`; virtual
* **Parameters:** Unreal overlap event arguments.
* **Returns:** Nothing.
* **Behavior:** Casts `OtherComp` to an interactable component and ignores invalid/inactive targets and the owner itself. Otherwise adds the component and its owner to weak tracking sets.

### `OnInteractionSphereEndOverlap`
```cpp
virtual void OnInteractionSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
```
* **Specifiers:** Protected `UFUNCTION()`; virtual
* **Parameters:** Unreal overlap-end event arguments.
* **Returns:** Nothing.
* **Behavior:** Removes the component from tracking. It removes the actor only if no remaining filtered interactable component belonging to that actor is in range.

### `IsInsideSphere`
```cpp
bool IsInsideSphere(const UPrimitiveComponent* InteractableComponent) const;
```
* **Specifiers:** Protected C++ only
* **Parameters:** `InteractableComponent` — Component to measure; may be null.
* **Returns:** True if valid and its component location is within the squared interaction range of the owner's actor location.
* **Behavior:** Returns false if component or owner is invalid; uses center-to-center distance, not full component bounds.

### `CheckActorsInInsideRadius`
```cpp
void CheckActorsInInsideRadius();
```
* **Specifiers:** Protected C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Clears tracked sets, iterates actors in the world (excluding owner and actors being destroyed), and adds active, registered, query-enabled interactable primitive components passing `IsInsideSphere`.

## Lifecycle & Usage Notes

The sphere is created during authoritative base setup. `InteractionRange` is copied into its radius then; changing the range afterward does not resize it until `RestartInteraction()` rebuilds the sphere. The separate distance filter is component-center based and also checks the current range.

## Related
* [Interaction Detection](limen-interaction-system-interaction-detection.md)
* [Interaction Detection Quick Start](limen-interaction-quickstart-interaction-detection.md)
* [ULimenInteractionComponent](limen-interaction-api-ulimen-interaction-component.md)