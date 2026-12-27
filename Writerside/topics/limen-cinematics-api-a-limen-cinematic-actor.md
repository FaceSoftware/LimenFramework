# ALimenCinematicActor

 | |
 :--- | :--- |
 **Module** | `LimenCinematics` |
 **Header** | `#include "Actors/LimenCinematicActor.h"` |
 **Inherits** | `ALimenGameplayActor` |
 **Reflection** | `UCLASS(Abstract, Blueprintable)` |

## Purpose & Role

`ALimenCinematicActor` is an abstract actor for taking over a player's view during a cinematic. It owns an optional primary camera component, saves the player's current view target, switches to itself using configurable view-target transitions, and coordinates cinematic mode and pawn input around those transitions.

Use a Blueprint or C++ subclass to supply the cinematic presentation and optionally override the view-target hooks. The base class does not start itself automatically: gameplay code must call `StartCinematic` with a valid player controller. It restores the saved target when stopped or cancelled and also cancels during `EndPlay`.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `MainCameraComponentName` | `static const FName` | `"MainCamera"` | C++ constant | Name passed to creation of the optional default camera component. |
 `CameraComponent` | `TObjectPtr<UCameraComponent>` | Optional default subobject named `MainCamera` | `EditAnywhere, BlueprintReadOnly` | The default cinematic camera, attached to the actor's root when created. The actor can still discover and apply post-process settings to other camera components it owns. |
 `ViewTargetInTransitionParams` | `FViewTargetTransitionParams` | Blend exponent `1.0`, `VTBlend_EaseIn`, blend time `0.0`, outgoing view not locked | `EditAnywhere, BlueprintReadWrite` | Parameters passed to `SetViewTarget` when taking control. A non-positive blend time completes the transition hook immediately. |
 `ViewTargetOutTransitionParams` | `FViewTargetTransitionParams` | Blend exponent `1.0`, `VTBlend_EaseIn`, blend time `0.0`, outgoing view not locked | `EditAnywhere, BlueprintReadWrite` | Parameters passed when restoring the saved view target. A non-positive blend time completes restoration immediately. |
 `CinematicCamerasPostProcessSettings` | `FPostProcessSettings` | Engine-initialized settings; not assigned in the constructor | `EditAnywhere, BlueprintReadWrite, meta=(EditCondition="bOverrideCamerasPostProcessSettings")` | Settings copied to discovered camera components when the override flag is enabled. |
 `bOverrideCamerasPostProcessSettings` | `bool` | `false` (not set true by the constructor) | `EditAnywhere, BlueprintReadWrite` | Enables applying the configured post-process settings with blend weight `1.0` to owned camera components. |

The saved view target, controlling player, transition timer, play-state flag, and discovered camera list are private implementation state rather than configurable properties.

## Functions

### `ALimenCinematicActor`

```cpp
explicit ALimenCinematicActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor
* **Parameters:** `ObjectInitializer` — Unreal object initializer; defaults to `FObjectInitializer::Get()`.
* **Returns:** None.
* **Behavior:** Disables actor ticking, sets both transition defaults, initializes cinematic-playing state to false, creates a scene root, and creates the optional `MainCamera` component attached to that root when available.

### `BeginPlay`

```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base implementation. If `bOverrideCamerasPostProcessSettings` is true, gathers the actor's camera components and copies the configured settings to each with post-process blend weight `1.0`.

### `EndPlay`

```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** C++ override
* **Parameters:** `EndPlayReason` — Unreal's reason for ending play; passed to the base implementation.
* **Returns:** None.
* **Behavior:** Cancels any active cinematic before calling the base `EndPlay`, clearing its transition timer and restoring view/input state where the player controller is still valid.

### `StartCinematic`

```cpp
virtual void StartCinematic(APlayerController* InPlayerController);
```
* **Specifiers:** C++ only; virtual
* **Parameters:** `InPlayerController` — Controller whose view is to be taken over. A null or invalid controller is ignored.
* **Returns:** None.
* **Behavior:** Does nothing if already playing, the controller is invalid, or the actor has no world. Otherwise stores the controller and its current view target (unless an original target is already saved), enables cinematic mode, and sets this actor as the view target with `ViewTargetInTransitionParams`. It marks the cinematic active, then calls the internal view-target hook immediately for a non-positive blend time or schedules it for the configured blend duration.

### `StopCinematic`

```cpp
virtual void StopCinematic();
```
* **Specifiers:** C++ only; virtual
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Does nothing unless the cinematic is active. If the saved controller is no longer valid, delegates to `CancelCinematic`. Otherwise clears the transition timer and requests restoration of the saved view target using `ViewTargetOutTransitionParams`. Restoration bookkeeping runs immediately for a non-positive blend time, or after the configured blend duration. This method expects the actor's world to remain available while an active transition is stopped.

### `CancelCinematic`

```cpp
virtual void CancelCinematic();
```
* **Specifiers:** C++ only; virtual
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Clears the transition timer if the world exists. If active, switches a still-valid controller directly back to the saved view target without a blend, clears the active flag, and runs `OnViewTargetRestored`. If not active, it returns after clearing the timer.

### `IsCinematicPlaying`

```cpp
bool IsCinematicPlaying() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The actor's current cinematic-playing flag.
* **Behavior:** Reads the flag set by `StartCinematic` and cleared by the internal restoration handler or cancellation.

### `GetOriginalViewTarget`

```cpp
AActor* GetOriginalViewTarget() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The saved view target, or `nullptr` when the weak reference is invalid or has been reset.
* **Behavior:** Returns the actor stored before this instance took view control; restoration clears that saved reference.

### `GetPostProcessSettings`

```cpp
const FPostProcessSettings& GetPostProcessSettings() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A const reference to `CinematicCamerasPostProcessSettings`.
* **Behavior:** Reads the settings configured for cinematic cameras; it does not check whether the override flag is enabled.

### `SetPostProcessSettings`

```cpp
void SetPostProcessSettings(const FPostProcessSettings& NewSettings);
```
* **Specifiers:** C++ only
* **Parameters:** `NewSettings` — Settings to store and, when applicable, apply to cameras.
* **Returns:** None.
* **Behavior:** Replaces the configured settings. If the override flag is enabled and the actor has begun play, finds its camera components and immediately applies the new settings with blend weight `1.0`.

### `OnViewTargetSetToSelf`

```cpp
virtual void OnViewTargetSetToSelf();
```
* **Specifiers:** C++ only; protected virtual extension hook
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** If the saved controller is valid and currently possesses a pawn, disables that pawn's input for this controller. It is called by the internal transition handler after the actor becomes the active view target.

### `OnViewTargetRestored`

```cpp
virtual void OnViewTargetRestored();
```
* **Specifiers:** C++ only; protected virtual extension hook
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** If the saved controller remains valid, re-enables input on its current pawn (if any) and turns cinematic mode off. It then resets both weak references, whether or not the controller was still valid.

### `CinematicStart`

```cpp
void CinematicStart();
```
* **Specifiers:** `UFUNCTION(BlueprintImplementableEvent)`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Blueprint extension event called after the view-target transition handler verifies the cinematic is still active and the controller is valid, then runs `OnViewTargetSetToSelf`. The base class declares no native implementation.

## Lifecycle & Usage Notes

- The actor does not tick. `StartCinematic` validates controller/world state before taking over the view; transition completion is handled immediately or with a world timer according to the blend time.
- `EndPlay` calls `CancelCinematic`, so pending transition timers are cleared and an active view is restored without waiting for a blend.
- The camera post-process override is applied during `BeginPlay`, and a later setter call reapplies it only when the actor has begun play and the override flag is enabled.
- `StopCinematic` restores the saved target with the configured outgoing blend; `CancelCinematic` restores it immediately. Subclasses can extend the two protected hooks and implement the Blueprint `CinematicStart` event.

## Related
* [Cinematic View Target](limen-cinematics-system-cinematic-view-target.md)
* [Cinematic View Target Quick Start](limen-cinematics-quickstart-cinematic-view-target.md)