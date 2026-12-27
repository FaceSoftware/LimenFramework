# ALimenCharacterBase

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Header** | `#include "Pawn/LimenCharacterBase.h"` |
 **Inherits** | `ACharacter` |
 **Reflection** | `UCLASS(Blueprintable)` |

## Purpose & Role

`ALimenCharacterBase` is the module's character foundation. Its constructor substitutes `ULimenMovementComponent` for the engine character movement component and creates a `ULimenAbilityComponent`; controller changes cache Limen and engine player references and prepare that ability component. It also supplies controller-aware `UInputComponent` activation, a visibility-channel look trace, cinematic-mode dispatch, and a notification-queue bridge for Limen player controllers. Use it as a project character base when those components and hooks are appropriate, or override the setup hook for character-specific ability initialization.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `AbilityComponent` | `TObjectPtr<ULimenAbilityComponent>` | Created as the `AbilityComponent` default subobject | `EditAnywhere, Category="Limen", BlueprintReadOnly` | Ability component activated on possession and prepared after controller changes. |
| `LimenBasePlayerController` | `TWeakObjectPtr<ALimenPlayerControllerBase>` | Unset | Private, `UPROPERTY()` | Cached controller cast from the current controller. |
| `LimenBasePlayerState` | `TWeakObjectPtr<ALimenPlayerStateBase>` | Unset | Private, `UPROPERTY()` | Cached Limen player state retrieved from the current controller, if any. |
| `PlayerController` | `TWeakObjectPtr<APlayerController>` | Unset | Private, `UPROPERTY()` | Cached player-controller cast used by input activation and notification routing. |

## Functions

### `ALimenCharacterBase`

```cpp
explicit ALimenCharacterBase(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** `InObjectInitializer` — Unreal initializer used to replace the character movement component class.
* **Returns:** None.
* **Behavior:** Installs `ULimenMovementComponent`, enables actor and movement-component ticking, sets controller-yaw rotation and movement defaults (including `MaxWalkSpeed` of `400.f`, crouch/jump/walk capabilities, and flat-base floor checks), configures the mesh when present, and creates the ability component.

### `BeginPlay`

```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls only the superclass implementation.

### `NotifyControllerChanged`

```cpp
virtual void NotifyControllerChanged() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the superclass; refreshes cached `APlayerController`, `ALimenPlayerControllerBase`, and `ALimenPlayerStateBase` references from `GetController()`; then calls `SetupAbilityComponentInternal`.

### `EnableInput`

```cpp
virtual void EnableInput(APlayerController* InPlayerController) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `InPlayerController` — controller passed to the superclass and compared with the cached controller.
* **Returns:** None.
* **Behavior:** Calls `Super::EnableInput`. If the argument equals the cached player controller, finds an `UInputComponent` on this actor; if one exists, calls `Activate()` on it. If no component is found, the method returns without further effect.

### `DisableInput`

```cpp
virtual void DisableInput(APlayerController* InPlayerController) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `InPlayerController` — controller passed to the superclass and compared with the cached controller.
* **Returns:** None.
* **Behavior:** Calls `Super::DisableInput`. If the argument equals the cached player controller, finds an `UInputComponent` on this actor; if one exists, calls `Deactivate()` on it. If no component is found, the method returns without further effect.

### `PossessedBy`

```cpp
virtual void PossessedBy(AController* NewController) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `NewController` — controller taking possession.
* **Returns:** None.
* **Behavior:** Calls the superclass, then invokes `AbilityComponent->Activate(false)`.

### `SetCinematicMode`

```cpp
virtual void SetCinematicMode(bool bInCinematicMode, bool bHidePlayer, bool bAffectsHUD, bool bAffectsMovement, bool bAffectsTurning);
```
* **Specifiers:** C++ virtual.
* **Parameters:** `bInCinematicMode` — requested cinematic state; `bHidePlayer`, `bAffectsHUD`, `bAffectsMovement`, `bAffectsTurning` — requested cinematic effects.
* **Returns:** None.
* **Behavior:** Asserts authority. If the current controller is a player controller, calls its `SetCinematicMode` with all five supplied flags, including `bHidePlayer`; then sends a reliable multicast with the state and HUD/movement/turning flags. The multicast's base implementation applies the Limen HUD portion locally: when `bAffectsHUD` is true and the receiving controller is local with an `ALimenBaseHUD`, it hides the HUD while entering cinematic mode and shows it when leaving. The multicast body does not itself apply movement or turning changes.

### `QueueNotification`

```cpp
UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category="Limen|Notifications")
virtual bool QueueNotification(const FNotificationParams& InParams);
```
* **Specifiers:** `BlueprintCallable, BlueprintCosmetic`, virtual.
* **Parameters:** `InParams` — notification parameters copied into a shared `FLimenNotification` instance.
* **Returns:** `false` when the character has no controller, is controlled by an AI controller, has no player-controller HUD, or that HUD has no `ULimenNotificationComponent`; otherwise returns `true` after queuing.
* **Behavior:** Rejects an unpossessed character and AI controllers. For a player-controlled character, it resolves the cached player controller and its HUD, then finds the HUD's notification component. If any required controller/HUD/component is missing it returns `false` (logging the AI, missing HUD, and missing-component cases); otherwise it calls `QueueNotification` with a shared `FLimenNotification` made from `InParams`.

### `GetLimenBasePlayerController`

```cpp
ALimenPlayerControllerBase* GetLimenBasePlayerController() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Cached Limen player controller, or `nullptr` when the current controller is not that type or the weak reference expired.
* **Behavior:** Resolves the cached weak pointer.

### `GetAbilityComponent`

```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Character")
ULimenAbilityComponent* GetAbilityComponent() const;
```
* **Specifiers:** `BlueprintCallable`, category `Limen|Character`.
* **Parameters:** None.
* **Returns:** The owned ability component.
* **Behavior:** Returns `AbilityComponent.Get()`.

### `GetPlayerController`

```cpp
APlayerController* GetPlayerController() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Cached engine player controller or `nullptr`.
* **Behavior:** Resolves the cached weak pointer.

### `GetLookTarget`

```cpp
UFUNCTION(BlueprintCallable)
FVector GetLookTarget(const float MaxDistance) const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `MaxDistance` — trace length from the character's eyes; no range validation is performed.
* **Returns:** Visibility trace hit location, or the end point at `MaxDistance` when no blocking hit is found.
* **Behavior:** Gets the actor eye viewpoint, traces on `ECC_Visibility` along its direction while ignoring this character, and returns the hit location or computed endpoint.

### `CanJumpInternal_Implementation`

```cpp
virtual bool CanJumpInternal_Implementation() const override;
```
* **Specifiers:** C++ override, protected.
* **Parameters:** None.
* **Returns:** Result of `JumpIsAllowedInternal()`.
* **Behavior:** Does not call the superclass implementation; directly returns the internal jump-allowed check.

### `GetLimenBasePlayerState`

```cpp
ALimenPlayerStateBase* GetLimenBasePlayerState() const;
```
* **Specifiers:** C++ only, protected.
* **Parameters:** None.
* **Returns:** Cached Limen player state, or `nullptr` if unavailable.
* **Behavior:** Resolves the cached weak pointer.

### `SetupAbilityComponent`

```cpp
virtual void SetupAbilityComponent(ULimenAbilityComponent* InAbilityComponent);
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** `InAbilityComponent` — component that has completed its ready event.
* **Returns:** None.
* **Behavior:** Empty extension hook in this base implementation. `SetupAbilityComponentInternal` binds it to the component's `OnAbilityComponentReady` delegate for this object.

### `Multicast_SetCinematicMode`

```cpp
UFUNCTION(NetMulticast, Reliable)
void Multicast_SetCinematicMode(bool bInCinematicMode, bool bAffectsHUD, bool bAffectsMovement, bool bAffectsTurning);
```
* **Specifiers:** Reliable network multicast, protected.
* **Parameters:** Cinematic state and HUD/movement/turning effect flags supplied by `SetCinematicMode`.
* **Returns:** None.
* **Behavior:** Resolves the current player controller and returns unless HUD effects were requested and the controller is local. If its HUD is an `ALimenBaseHUD`, calls `HideHUD` when entering cinematic mode or `ShowHUD` when leaving. The implementation does not directly apply movement or turning effects.

### `SetupAbilityComponentInternal`

```cpp
void SetupAbilityComponentInternal(ULimenAbilityComponent* InAbilityComponent);
```
* **Specifiers:** C++ only, private.
* **Parameters:** `InAbilityComponent` — component to initialize and optionally activate.
* **Returns:** None.
* **Behavior:** If the ready delegate is not already bound to this character, binds `SetupAbilityComponent`; when this character has authority and a controller, calls `Activate()` on the component.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `FCharacterCrouchDelegate` | `void(bool bIsCrouched)` | Declared as a dynamic multicast delegate type in the header; this class does not declare or broadcast an instance. |
| `FInputDelegate` | `void()` | Declared as a native multicast delegate type in the header; this class does not declare or broadcast an instance. |

## Lifecycle & Usage Notes

The ability component is created as a default subobject. `NotifyControllerChanged` caches controller/player-state references and binds the ready callback; the internal setup activates the component only on authority when a controller exists. `PossessedBy` also activates it with `false`. The input overrides activate/deactivate an `UInputComponent` only when the passed controller matches the cached player controller, and safely do nothing when that component is absent. Notification queuing returns `false` when the character is unpossessed, AI-controlled, or lacks the required player HUD notification component. `SetCinematicMode` must be called with authority; it delegates engine cinematic flags to a player controller and its multicast toggles Limen HUD visibility on a local controller when requested.

## Related
* [Character Base System](limen-game-framework-system-character-base.md)
* [Quick Start: Character Base](limen-game-framework-quickstart-character-base.md)
* [Module Overview](limen-game-framework-overview.md)