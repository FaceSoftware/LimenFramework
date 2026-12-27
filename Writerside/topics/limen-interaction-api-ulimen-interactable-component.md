# ULimenInteractableComponent

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/Interactable/LimenInteractableComponent.h"` |
 **Inherits** | `UBoxComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenInteractableComponent` is a replicated box collision component that marks an actor component as a valid interaction target. It owns the active-state context and broadcasts interaction and hover events. Detectors identify this component; `ALimenInteractable` optionally binds to its delegates and forwards them into actor-level hooks and delegates.

Its collision settings also provide the integration boundary for physics interaction. The detector asks `AllowPhysicsInteraction()` and separately checks physics simulation before grabbing a body. The optional proxy flag lets the interaction detector replace a streamed-level target with a spawned actor clone when an interaction starts.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `bAllowPhysicsInteraction` | `bool` | `false` | `UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interactable Area")` | Allows physics interaction detectors to grab this component, provided it also simulates physics and has an appropriate context. |
 `bUsedAsProxyInteractable` | `bool` | `false` | `UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interactable Area")` | Marks this target for proxy replacement during interaction. The detector clones the owner and clears this flag on cloned interactable components to prevent recursive cloning. |

## Functions

### `ULimenInteractableComponent`
```cpp
ULimenInteractableComponent();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** A box-based interactable component.
* **Behavior:** Requests component initialization, disables ticking, enables overlap generation, replication and auto-activation, and initializes both feature flags to false.

### `GetLifetimeReplicatedProps`
```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** Override
* **Parameters:** `OutLifetimeProps` — Unreal replication-property output.
* **Returns:** Nothing.
* **Behavior:** Registers `InteractionParams` and `ReplicatedGuid` for replication with rep-notify/push-model parameters.

### `InitializeComponent`
```cpp
virtual void InitializeComponent() override;
```
* **Specifiers:** Override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the base implementation, sets the collision profile to `OverlapAllDynamic`, and on an authoritative owner creates a new GUID and marks it dirty for replication.

### `Activate` / `Deactivate`
```cpp
virtual void Activate(bool bReset) override;
virtual void Deactivate() override;
```
* **Specifiers:** Overrides
* **Parameters:** `bReset` — Passed to base activation.
* **Returns:** Nothing.
* **Behavior:** Activation calls the base implementation, restores cached collision mode/responses, and restores physics simulation if deactivation had disabled it. Deactivation is a no-op if already inactive; otherwise it caches collision state and simulation state, disables simulation when needed, ignores all collision channels, and disables collision.

### `Interact` / `StopInteraction`
```cpp
virtual void Interact(AController* InController, APawn* InPawn);
virtual void StopInteraction(AController* InController, APawn* InPawn);
```
* **Specifiers:** C++ virtual
* **Parameters:** `InController`, `InPawn` — Interaction participant context; may be null.
* **Returns:** Nothing.
* **Behavior:** On an authoritative owner, updates and marks replicated `InteractionParams` with the supplied context and active flag (`true` for start, `false` for stop). Both methods broadcast their corresponding delegate on the local instance regardless of authority.

### `NotifyHover` / `NotifyUnHover`
```cpp
virtual void NotifyHover(AController* Controller, APawn* Pawn);
virtual void NotifyUnHover(AController* Controller, APawn* Pawn);
```
* **Specifiers:** C++ virtual
* **Parameters:** `Controller`, `Pawn` — User entering or leaving hover; may be null.
* **Returns:** Nothing.
* **Behavior:** Broadcasts `OnHoverStart` or `OnHoverEnd` with the supplied context. No replicated hover-state field is maintained here.

### `AllowPhysicsInteraction`
```cpp
virtual bool AllowPhysicsInteraction() const;
```
* **Specifiers:** C++ virtual
* **Parameters:** None.
* **Returns:** The configured `bAllowPhysicsInteraction` value.
* **Behavior:** Exposes the physics permission setting to detector code.

### `IsBeingInteracted`
```cpp
virtual bool IsBeingInteracted() const;
```
* **Specifiers:** C++ virtual
* **Parameters:** None.
* **Returns:** The replicated active-interaction flag.
* **Behavior:** Reads `InteractionParams.bIsBeingInteracted`.

### `GetReplicatedGuid`
```cpp
const FGuid& GetReplicatedGuid() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A const reference to this component's GUID.
* **Behavior:** Returns the identifier assigned during authoritative component initialization and used by interaction target replication.

### `UsedAsProxyInteractable`
```cpp
bool UsedAsProxyInteractable() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Whether the proxy flag is set.
* **Behavior:** Returns `bUsedAsProxyInteractable`.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnInteract` | `FInteractableComponentDelegate(AController* InteractionController, APawn* InteractionPawn)` | Whenever `Interact` is invoked locally, including from the replicated-state callback. |
 `OnInteractionStopped` | `FInteractableComponentDelegate(AController* InteractionController, APawn* InteractionPawn)` | Whenever `StopInteraction` is invoked locally, including from the replicated-state callback. |
 `OnHoverStart` | `FInteractableComponentDelegate(AController* InteractionController, APawn* InteractionPawn)` | `NotifyHover` is called by the detector when this target enters hover. |
 `OnHoverEnd` | `FInteractableComponentDelegate(AController* InteractionController, APawn* InteractionPawn)` | `NotifyUnHover` is called by the detector when this target leaves hover. |

## Lifecycle & Usage Notes

The GUID is generated only by the authority during `InitializeComponent`; target matching on clients relies on receiving the same replicated GUID. Deactivation intentionally saves the collision and physics-simulation settings before disabling them, so reactivation restores the cached state. Interaction state replicates to all; the callback replays the appropriate delegate notification rather than directly mutating unrelated actor state.

## Related
* [Interactables](limen-interaction-system-interactables.md)
* [Interactables Quick Start](limen-interaction-quickstart-interactables.md)
* [FInteractionParams](limen-interaction-api-finteraction-params.md)
* [ALimenInteractable](limen-interaction-api-alimen-interactable.md)