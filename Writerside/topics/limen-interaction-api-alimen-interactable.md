# ALimenInteractable

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Interactables/LimenInteractable.h"` |
 **Inherits** | `ALimenGameplayActor`, `ILimenSaveObjectInterface` |
 **Reflection** | `UCLASS(BlueprintType, Blueprintable)` |

## Purpose & Role

`ALimenInteractable` is an actor base class that converts the lower-level events from attached `ULimenInteractableComponent` instances into actor-level hooks, state and multicast delegates. Subclass it when the actor itself needs interaction behavior or needs stable save identity. It does not perform target detection; detector components call the attached interactable components.

During `PostInitializeComponents`, it binds to every attached interactable component. The default hooks update whether the actor has ever been interacted with and whether an interaction is currently continuous, while subclasses can override hover and interaction hooks.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `UniqueName` | `FName` | `NAME_None` | `UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interactable")` | Optional name returned by `GetUniqueDeterministicId()` for save identity. Set it consistently where a stable per-actor identity is required. |

## Functions

### `ALimenInteractable`
```cpp
explicit ALimenInteractable(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor
* **Parameters:** `InObjectInitializer` — Unreal actor initializer.
* **Returns:** A new interactable actor.
* **Behavior:** Initializes the `bWasInteracted` and continuous-interaction state to false.

### `PostInitializeComponents`
```cpp
virtual void PostInitializeComponents() override;
```
* **Specifiers:** Override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the base actor implementation and binds internal handlers to `OnHoverStart`, `OnHoverEnd`, `OnInteract` and `OnInteractionStopped` on every attached `ULimenInteractableComponent`.

### `GetInteractableComponents`
```cpp
template<typename ComponentClass = ULimenInteractableComponent>
TArray<ComponentClass*> GetInteractableComponents() const;
TArray<ULimenInteractableComponent*> GetInteractableComponents() const;
```
* **Specifiers:** C++ template and overload
* **Parameters:** `ComponentClass` — Optional component subclass to filter by in the template overload.
* **Returns:** All attached interactable components, or only those successfully cast to the requested derived class.
* **Behavior:** The template collects base interactable components and uses `Cast` to filter when the requested type differs from `ULimenInteractableComponent`. The non-template overload directly returns all attached base components.

### `IsBeingContinuouslyInteracted` / `HasBeenInteracted`
```cpp
bool IsBeingContinuouslyInteracted() const;
bool HasBeenInteracted() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Current continuous-interaction flag or whether the actor has ever received an interaction.
* **Behavior:** Reads the actor's internal interaction state. The default `Interact` sets both flags; `InteractionStopped` clears only the continuous flag.

### Save-data interface methods
```cpp
virtual bool ShouldSaveData() const override;
virtual bool ShouldLoadData() const override;
virtual void PreDataSaved() override;
virtual void PostDataSaved() override;
virtual void PreDataLoaded() override;
virtual void PostDataLoaded() override;
virtual FName GetUniqueDeterministicId() const override;
```
* **Specifiers:** `ILimenSaveObjectInterface` overrides
* **Parameters:** None.
* **Returns:** Both policy methods return `true`; `GetUniqueDeterministicId` returns `UniqueName`; the hooks return nothing.
* **Behavior:** The save/load callback implementations are empty. The actor opts into saving and loading but does not itself serialize custom payload through these hooks.

### `SetUniqueName`
```cpp
void SetUniqueName(const FName& NewUniqueName);
```
* **Specifiers:** C++ only
* **Parameters:** `NewUniqueName` — Explicit identifier to expose to the save system.
* **Returns:** Nothing.
* **Behavior:** Assigns `UniqueName`; it does not validate uniqueness or broadcast a change.

### `HoverStart` / `HoverEnd`
```cpp
virtual void HoverStart(AController* InController, APawn* InPawn);
virtual void HoverEnd(AController* InController, APawn* InPawn);
```
* **Specifiers:** Protected C++ virtual hooks
* **Parameters:** `InController`, `InPawn` — Hovering user context.
* **Returns:** Nothing.
* **Behavior:** Empty by default. Internal handlers call the corresponding virtual hook and then broadcast the matching actor delegate.

### `Interact` / `InteractionStopped`
```cpp
virtual void Interact(AController* InController, APawn* InPawn);
virtual void InteractionStopped(AController* InController, APawn* InPawn);
```
* **Specifiers:** Protected C++ virtual hooks
* **Parameters:** `InController`, `InPawn` — Interacting user context.
* **Returns:** Nothing.
* **Behavior:** Default `Interact` sets `bWasInteracted` and `bIsBeingContinuouslyInteracted` true. Default stop clears the continuous flag. Internal handlers invoke the hook and then broadcast the corresponding actor delegate.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnHoverStart` | `FInteractableDelegate(AController* Controller, APawn* Pawn)` | After the virtual `HoverStart` hook for each bound interactable-component hover start. |
 `OnHoverEnd` | `FInteractableDelegate(AController* Controller, APawn* Pawn)` | After `HoverEnd` for each bound component hover end. |
 `OnInteract` | `FInteractableDelegate(AController* Controller, APawn* Pawn)` | After `Interact` for each bound component interaction start. |
 `OnInteractionStopped` | `FInteractableDelegate(AController* Controller, APawn* Pawn)` | After `InteractionStopped` for each bound component stop. |

## Lifecycle & Usage Notes

Component bindings are established in `PostInitializeComponents`, after actor components exist. The implementation uses `AddUObject` and does not explicitly unbind in an actor teardown override. `bWasInteracted` is marked `SaveGame`; continuous state is an ordinary non-replicated member. The unique name defaults to none, so set it if the save system needs a deterministic identity.

## Related
* [Interactables](limen-interaction-system-interactables.md)
* [Interactables Quick Start](limen-interaction-quickstart-interactables.md)
* [ULimenInteractableComponent](limen-interaction-api-ulimen-interactable-component.md)