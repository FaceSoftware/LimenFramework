# ULimenCinematicInteractableComponent

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/Interactable/LimenCinematicInteractableComponent.h"` |
 **Inherits** | [`ULimenInteractableComponent`](limen-interaction-api-ulimen-interactable-component.md) |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

This specialized interactable component owns a cinematic camera and item socket and coordinates a player-controlled view transition around interaction. Player controllers receive a `OnCinematicTriggered` notification so game or Blueprint logic can decide when to call `StartCinematic`; AI controllers follow the ordinary base interaction path. The component does not choose the cinematic item automatically: assign an `ALimenGameplayActor` with `AddItem` before starting.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `CinematicCamera` | `TObjectPtr<UCameraComponent>` | Default subobject `CinematicCamera` | `UPROPERTY(BlueprintReadOnly)` | Camera attached to this component and used as a child of the owning actor while the view target is switched to that owner. |
 `ItemSocket` | `TObjectPtr<USceneComponent>` | Default subobject `ItemSocket` | `UPROPERTY(BlueprintReadOnly)` | Scene component where `ItemActor` is attached. |
 `CinematicCameraOffset` | `FTransform` | Default transform | `UPROPERTY(EditAnywhere, BlueprintReadOnly)` | Relative camera transform, applied when this property changes in editor. |
 `ItemSocketTransform` | `FTransform` | Default transform | `UPROPERTY(EditAnywhere, BlueprintReadOnly)` | Relative item-socket transform; also updated at runtime by `SetItemRelativeTransform`. |
 `TransitionParameters` | `FViewTargetTransitionParams` | Ease-in blend, 3 seconds, exponent 1, outgoing target not locked | `UPROPERTY(EditAnywhere, BlueprintReadWrite)` | View-target blend parameters used both to enter and restore the cinematic view. |

## Functions

### `ULimenCinematicInteractableComponent`
```cpp
ULimenCinematicInteractableComponent();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** A cinematic interactable component.
* **Behavior:** Creates the camera and item-socket default subobjects and configures the view transition defaults.

### `AttachSubComponents`
```cpp
void AttachSubComponents();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets up both subcomponents as children of this interactable component.

### `OnComponentCreated` / `EndPlay`
```cpp
virtual void OnComponentCreated() override;
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** Overrides
* **Parameters:** `EndPlayReason` — Unreal end-play reason for `EndPlay`.
* **Returns:** Nothing.
* **Behavior:** Creation attaches the camera and socket with their respective attachment rules, resets their world scales to one, and disables camera auto-activation. End play calls `FinishCinematic` if a delayed-stop timer remains active before invoking the base implementation.

### `PostEditChangeProperty`
```cpp
virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
```
* **Specifiers:** Editor-only override
* **Parameters:** `PropertyChangedEvent` — Changed property metadata.
* **Returns:** Nothing.
* **Behavior:** After the base editor hook, applies `CinematicCameraOffset` to the camera or `ItemSocketTransform` to the socket when that specific property changes; returns for an event without a property.

### `AddItem`
```cpp
UFUNCTION(BlueprintCallable)
void AddItem(ALimenGameplayActor* Item);
```
* **Specifiers:** BlueprintCallable
* **Parameters:** `Item` — Actor to display at the socket; null is ignored.
* **Returns:** Nothing.
* **Behavior:** Stores the item, attaches it to `ItemSocket` snapping location and rotation but not scale, then teleports it to the socket's world location and rotation. The attachment and teleport are checked with `verify`.

### `SetItemRelativeTransform`
```cpp
UFUNCTION(BlueprintCallable)
void SetItemRelativeTransform(const FTransform& NewTransform);
```
* **Specifiers:** BlueprintCallable
* **Parameters:** `NewTransform` — New relative socket transform.
* **Returns:** Nothing.
* **Behavior:** Stores the transform and immediately applies it to the socket.

### `Interact`
```cpp
virtual void Interact(AController* InController, APawn* InPawn) override;
```
* **Specifiers:** C++ override
* **Parameters:** `InController`, `InPawn` — Interaction participant context.
* **Returns:** Nothing.
* **Behavior:** Casts the controller to `APlayerController` and stores it and the pawn. For a non-player controller, calls the base implementation as an ordinary interaction. Then broadcasts `OnCinematicTriggered` with the stored player controller (possibly null) and pawn.

### `NotifyInteract`
```cpp
UFUNCTION(BlueprintCallable)
void NotifyInteract();
```
* **Specifiers:** BlueprintCallable
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Checks that a player controller is stored, then calls the base `Interact` using the saved controller and pawn. This is the explicit point to dispatch the underlying interactable interaction after cinematic-trigger handling.

### `StartCinematic`
```cpp
UFUNCTION(BlueprintCallable)
virtual void StartCinematic(APlayerController* InPlayerController, APawn* InPlayerPawn);
```
* **Specifiers:** BlueprintCallable; virtual
* **Parameters:** `InPlayerController`, `InPlayerPawn` — Required player context.
* **Returns:** Nothing.
* **Behavior:** Checks that the controller, pawn and item actor are non-null, stores them and the original view target, invokes `OnCinematicStarted`, then broadcasts `OnCinematicStart`.

### `StopCinematic`
```cpp
UFUNCTION(BlueprintCallable)
virtual void StopCinematic();
```
* **Specifiers:** BlueprintCallable; virtual
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets the controller's view target back to the saved target using `TransitionParameters`. If blend time is zero or negative it finishes immediately; otherwise it schedules `FinishCinematic` after the blend duration.

### `GetCurrentPlayerController` / `GetCurrentPawn` / `GetItemActor`
```cpp
APlayerController* GetCurrentPlayerController() const;
APawn* GetCurrentPawn() const;
ALimenGameplayActor* GetItemActor() const;
```
* **Specifiers:** Protected C++ only
* **Parameters:** None.
* **Returns:** The currently held weak reference, or null if unset/expired.
* **Behavior:** Exposes the stored cinematic participants and socket item to subclasses.

### `OnCinematicStarted` / `OnCinematicStopped`
```cpp
virtual void OnCinematicStarted();
virtual void OnCinematicStopped();
```
* **Specifiers:** Protected C++ virtual extension hooks
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The start hook activates the camera, disables pawn input, flushes pressed controller keys, changes the view target to the owning actor using the configured blend and adds the item to gameplay. The stop hook deactivates the camera, re-enables pawn input if the pawn remains valid, and removes the item from gameplay if valid.

### `FinishCinematic`
```cpp
void FinishCinematic();
```
* **Specifiers:** Private C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Clears and invalidates the stop timer, calls the stop extension hook, broadcasts `OnCinematicEnd`, then resets controller, pawn, original view target and item references.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnCinematicStart` | `FCinematicDelegate(APlayerController* PlayerController, APawn* PlayerPawn)` | After `StartCinematic` has stored the original view target and invoked its start hook. |
 `OnCinematicEnd` | `FCinematicDelegate(APlayerController* PlayerController, APawn* PlayerPawn)` | In `FinishCinematic`, after the stop hook and before participant references are reset. |
 `OnCinematicTriggered` | `FCinematicDelegate(APlayerController* PlayerController, APawn* PlayerPawn)` | Whenever `Interact` is invoked, after any non-player base interaction handling. |

## Lifecycle & Usage Notes

Call `AddItem` before `StartCinematic`, since start checks for a non-null item. The stop path assumes a valid stored controller and world when starting the view transition; call it only for a started cinematic. For a nonzero blend, end notification and reference cleanup happen after the blend timer, and `EndPlay` completes pending cleanup early. AI interactions do not start a cinematic.

## Related
* [Interactables](limen-interaction-system-interactables.md)
* [Interactables Quick Start](limen-interaction-quickstart-interactables.md)
* [ULimenInteractableComponent](limen-interaction-api-ulimen-interactable-component.md)