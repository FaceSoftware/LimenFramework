# ULimenInteractionComponent

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/Interaction/LimenInteractionComponent.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`ULimenInteractionComponent` owns the shared target/session logic for interaction detectors. It tracks the current, previous and active interactable component; broadcasts target-hover and interaction notifications; and synchronizes interaction parameters and target identity. It is abstract because a concrete detector must implement `UpdateInteraction` and normally `SetupInteraction`.

Add a concrete detector such as `ULimenLineTraceInteractionComponent`, `ULimenProximityInteractionComponent` or `ULimenPhysicsInteractionComponent` to an actor. The base class does not choose targets itself. It enables component ticking, replication and auto-activation by default, but calls the detector setup only when `BeginPlay` runs on an authoritative owner.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `bDebugMode` | `bool` | `false` | `UPROPERTY(EditAnywhere, Category="Interaction Component")`, editor-only data | Enables derived detector debug drawing when compiled with editor-only data. In non-editor builds `DebugMode()` always returns false. |
 `InteractionRange` | `float` | `0.f` | `UPROPERTY(EditAnywhere, Category="Interaction Component", meta=(ClampMin=0))` | Maximum range used by the detector and by the base view-end calculation. Creation clamps negative values; the setter also replaces non-finite values with zero. |

## Functions

### `IsInteractableActor`
```cpp
static bool IsInteractableActor(const AActor* InActor);
```
* **Specifiers:** C++ only
* **Parameters:** `InActor` — Candidate actor; may be null.
* **Returns:** `true` only if the actor is valid, not being destroyed, and has a `ULimenInteractableComponent`.
* **Behavior:** Performs an actor-level component lookup; it does not check whether that component is active.

### `ULimenInteractionComponent`
```cpp
explicit ULimenInteractionComponent(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor
* **Parameters:** `InObjectInitializer` — Unreal object initializer.
* **Returns:** A new abstract interaction component.
* **Behavior:** Enables replication, auto-activation and per-frame ticking; initializes range to zero and interaction state to inactive. Editor debug mode starts disabled.

### `GetLifetimeReplicatedProps`
```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** Override
* **Parameters:** `OutLifetimeProps` — Unreal replication-property output.
* **Returns:** Nothing.
* **Behavior:** Registers `InteractionParams` and `InteractionUpdateData` for owner-only replication with rep-notify and push-model parameters.

### `OnComponentCreated`
```cpp
virtual void OnComponentCreated() override;
```
* **Specifiers:** Override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the base implementation and clamps a negative `InteractionRange` to zero.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** Override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the base implementation and invokes `SetupInteraction()` only when an owner exists and has authority.

### `EndPlay`
```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** Override
* **Parameters:** `EndPlayReason` — Unreal end-play reason.
* **Returns:** Nothing.
* **Behavior:** Stops an active interaction, sends hover-end notification to the previous target if still valid, resets current and previous targets, then calls the base implementation.

### `TickComponent`
```cpp
virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
```
* **Specifiers:** Override
* **Parameters:** Standard component tick arguments.
* **Returns:** Nothing.
* **Behavior:** Clears and recomputes the target through `UpdateInteraction`. If an active target vanishes or changes, it stops that session. When target identity changes, it updates replicated actor/GUID data, sends old/new hover notifications, broadcasts `OnInteractableHover`, then records the target as previous.

### `SetupInteractionParams`
```cpp
void SetupInteractionParams(AController* Controller, APawn* Pawn);
```
* **Specifiers:** C++ only
* **Parameters:** `Controller`, `Pawn` — Context to associate with future interaction calls; either may be null.
* **Returns:** Nothing.
* **Behavior:** Does nothing unless the owner is valid and authoritative. Otherwise stores the pair in `FRepInteractionParams` and marks it dirty for push replication.

### `GetInteractionRange` / `SetInteractionRange`
```cpp
float GetInteractionRange() const;
void SetInteractionRange(const float NewValue);
```
* **Specifiers:** C++ only
* **Parameters:** `NewValue` — Requested range; finite values are clamped to at least zero.
* **Returns:** The getter returns the configured range; the setter returns nothing.
* **Behavior:** The setter maps NaN and infinities to zero. It changes the range value but does not automatically rebuild a detector's already-created collision volume; use the relevant detector's restart/reconfiguration path if it requires setup again.

### `DebugMode`
```cpp
bool DebugMode() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The editor debug flag when editor-only data exists; otherwise false.
* **Behavior:** Reports whether a derived detector should draw debug geometry.

### `RestartInteraction`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Interaction")
virtual void RestartInteraction();
```
* **Specifiers:** BlueprintCallable; virtual
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Base implementation is empty. Detectors may override it to rebuild detection state; proximity detection calls its setup routine.

### `Interact`
```cpp
virtual void Interact();
virtual bool Interact(const AActor* SpecificInteractable);
virtual bool Interact(ULimenInteractableComponent* SpecificInteractableComponent);
```
* **Specifiers:** C++ virtual overloads
* **Parameters:** `SpecificInteractable` — Actor to resolve; `SpecificInteractableComponent` — Explicit target component.
* **Returns:** The actor/component overloads report whether a valid interaction was initiated. The no-argument overload returns nothing.
* **Behavior:** The no-argument overload uses the network-prediction macro to run `InteractInternal` locally and call `Server_Interact` as needed. The actor overload rejects invalid/non-interactable actors and resolves their first interactable component. The component overload is authority-only, rejects an already active session and invalid/inactive/destroying targets, records the target, invokes its `Interact` with stored controller/pawn, and multicasts the local interaction event if the session remains active.

### `StopInteraction`
```cpp
virtual void StopInteraction();
```
* **Specifiers:** C++ virtual
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Routes through the network-prediction macro to stop locally and/or invoke `Server_StopInteract`. The internal stop clears active state, calls the target's stop method when valid, then multicasts stop notification.

### `GetInteractionController` / `GetInteractionPawn`
```cpp
AController* GetInteractionController() const;
APawn* GetInteractionPawn() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The stored controller or pawn, or null if absent/expired.
* **Behavior:** Reads the weak UObject pointers in the replicated interaction parameter structure.

### `GetCurrentInteractableComponent`
```cpp
ULimenInteractableComponent* GetCurrentInteractableComponent() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Current detected target, or null if no longer valid.
* **Behavior:** Returns the weak current-target pointer; it is not necessarily the active interaction target.

### `GetOwnerViewPoint`
```cpp
bool GetOwnerViewPoint(FVector& Start, FVector& End) const;
```
* **Specifiers:** C++ only
* **Parameters:** `Start`, `End` — Outputs for the view origin and range endpoint.
* **Returns:** False unless the owner is a pawn or controller.
* **Behavior:** Gets eyes/view location and rotation from the owning pawn or controller, then computes `End = Start + ViewDirection * InteractionRange`.

### `SetupInteraction`
```cpp
virtual void SetupInteraction();
```
* **Specifiers:** Protected C++ virtual
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty base hook called at authoritative `BeginPlay`; detector subclasses create their target-query resources here.

### `UpdateInteraction`
```cpp
virtual void UpdateInteraction(const float DeltaTime) PURE_VIRTUAL(ULimenInteractionComponent::UpdateInteraction, );
```
* **Specifiers:** Protected pure-virtual Unreal hook
* **Parameters:** `DeltaTime` — Frame time supplied from component tick.
* **Returns:** Nothing.
* **Behavior:** Subclasses must update target detection and normally call `SetCurrentInteractable`.

### `SetCurrentInteractable`
```cpp
void SetCurrentInteractable(ULimenInteractableComponent* InComponent);
```
* **Specifiers:** Protected C++ only
* **Parameters:** `InComponent` — New detected target; may be null.
* **Returns:** Nothing.
* **Behavior:** Replaces the weak current target; hover transitions are emitted later by `TickComponent`.

### `Interacted` / `InteractionStopped`
```cpp
virtual void Interacted(ULimenInteractableComponent* Component);
virtual void InteractionStopped(ULimenInteractableComponent* Component);
```
* **Specifiers:** Protected C++ virtual hooks
* **Parameters:** `Component` — Target involved in the event; may be null.
* **Returns:** Nothing.
* **Behavior:** `Interacted` broadcasts `OnInteract` with the target owner and component. The base stop hook is empty. Derived classes can customize local notification behavior.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnInteractableHover` | `FInteractableHover(AActor* InteractableActor, ULimenInteractableComponent* Interactable)` | Each local target transition during tick; replicated target updates also broadcast on clients. New target arguments can be null when leaving a target. |
 `OnInteract` | `FInteractableHover(AActor* InteractableActor, ULimenInteractableComponent* Interactable)` | When the interaction multicast invokes `Interacted`; base implementation broadcasts the target owner and component. |

## Lifecycle & Usage Notes

The component and target state use replication; `SetupInteractionParams` and explicit component interaction require authority. `BeginPlay` only initializes detector resources on authority, while client target presentation is driven by replicated actor/GUID state. `InteractInternal` can spawn a replacement actor for targets marked as proxy interactables; it finds the cloned component by component name and clears proxy flags on all interactable components of the clone. Ensure the corresponding component exists on the client for GUID resolution.

## Related
* [Interaction Detection](limen-interaction-system-interaction-detection.md)
* [Interaction Detection Quick Start](limen-interaction-quickstart-interaction-detection.md)
* [ULimenLineTraceInteractionComponent](limen-interaction-api-ulimen-line-trace-interaction-component.md)
* [ULimenPhysicsInteractionComponent](limen-interaction-api-ulimen-physics-interaction-component.md)
* [ULimenProximityInteractionComponent](limen-interaction-api-ulimen-proximity-interaction-component.md)