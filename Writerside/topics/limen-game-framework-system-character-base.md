# Character Base

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Entry Point** | `ALimenCharacterBase` |
 **Dependencies** | `Engine`, `LimenCore` (log macros), `LimenLocomotion`, `LimenAbilitySystem`, `LimenNotifications`, `AIModule` |

## Overview & Problem Solved

`ALimenCharacterBase` is a ready-configured `ACharacter`. It replaces the movement component with `ULimenMovementComponent`, creates a `ULimenAbilityComponent`, keeps references to the controlling controller and player state, and can queue on-screen notifications for its player.

It contains no input bindings and no camera. Subclass it for player or AI characters that use Limen locomotion and abilities.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenCharacterBase`](limen-game-framework-api-limen-character-base.md) | Character base class. |
 `ULimenMovementComponent` | Replaces the default `CharacterMovementComponent` (`LimenLocomotion`). |
 `ULimenAbilityComponent` | Default subobject named `AbilityComponent` (`LimenAbilitySystem`). |
 `ULimenNotificationComponent` | Looked up on the player's HUD by `QueueNotification` (`LimenNotifications`). |
 [`ALimenPlayerControllerBase`](limen-game-framework-api-limen-player-controller-base.md), [`ALimenPlayerStateBase`](limen-game-framework-api-limen-player-state-base.md) | Cached on controller change. |
 [`ALimenBaseHUD`](limen-game-framework-api-limen-base-hud.md) | Hidden and shown by cinematic mode. |
 `FCharacterCrouchDelegate`, `FInputDelegate` | Delegate types declared in the header; the class declares no members of these types. |

## Lifecycle & Data Flow

### Initialization

The constructor applies these settings:

 Setting | Value |
 :--- | :--- |
 `bUseControllerRotationYaw` | `true` |
 `bUseControllerRotationPitch`, `bUseControllerRotationRoll` | `false` |
 `bUseControllerDesiredRotation` | `true` |
 `bOrientRotationToMovement` | `false` |
 `MaxWalkSpeed` | `400` |
 `bCanWalkOffLedges`, `bCanWalkOffLedgesWhenCrouching` | `true` |
 Nav agent | crouch, jump and walk enabled; fly and swim disabled |
 `bUseFlatBaseForFloorChecks` | `true` |
 Capsule | can affect navigation |
 Mesh | casts shadow, visible to everyone including the owner |

`NotifyControllerChanged` then runs on each control change:

1. Calls `Super`.
2. Caches the controller as `APlayerController` and `ALimenPlayerControllerBase`, and its `ALimenPlayerStateBase`.
3. Binds `AbilityComponent->OnAbilityComponentReady` to `SetupAbilityComponent` if this object is not already bound.
4. On the authority, if a controller exists, activates the ability component.

`PossessedBy` calls `Super` and then `AbilityComponent->Activate(false)`.

<!-- TODO: verify OnAbilityComponentReady (LimenAbilitySystem) fires after binding and on clients; this module only binds it -->

### Runtime Execution

**Jumping**

`CanJumpInternal_Implementation` returns `JumpIsAllowedInternal()`. The engine's extra "not crouched" condition is removed, so a crouched character is allowed to attempt a jump.

**Input**

`EnableInput` and `DisableInput` call `Super`. If the argument equals the cached player controller, they look up the character's `UInputComponent` and activate or deactivate it. A character without an input component is left unchanged.

**Notifications**

`QueueNotification(Params)` (`BlueprintCallable`, `BlueprintCosmetic`):

1. Returns `false` without logging if the character has no controller.
2. Returns `false` with an error log if the controller is an AI controller.
3. Returns `false` with an error log if there is no cached player controller or it has no HUD. This includes remote players on a server.
4. Finds a `ULimenNotificationComponent` on the HUD. Returns `false` with an error log if there is none.
5. Queues a new `FLimenNotification` built from the parameters and returns `true`.

`ALimenBaseHUD` does not create a notification component; your HUD subclass must add one.

**Look target**

`GetLookTarget(MaxDistance)` traces `ECC_Visibility` from the eyes viewpoint, ignoring itself. It returns the hit location, or the point at maximum range.

**Cinematic mode**

`SetCinematicMode(bInCinematicMode, bHidePlayer, bAffectsHUD, bAffectsMovement, bAffectsTurning)` is a server-side entry point:

1. Asserts authority with `check(HasAuthority())`.
2. If the controller is a player controller, calls the engine's `APlayerController::SetCinematicMode` with all five arguments.
3. Calls the reliable multicast `Multicast_SetCinematicMode`, which carries every argument except `bHidePlayer`.

The multicast implementation only handles the Limen UMG widgets, which the engine's HUD flag does not cover. It acts when `bAffectsHUD` is `true`, the controller on that machine is a local player controller, and its HUD is an `ALimenBaseHUD`. It calls `HideHUD()` when entering cinematic mode and `ShowHUD()` when leaving it. On every other machine, and for AI-controlled characters, it returns without doing anything.

**Accessors**

 Function | Returns |
 :--- | :--- |
 `GetAbilityComponent()` | The ability component (`BlueprintCallable`). |
 `GetPlayerController()` | Cached player controller, or `nullptr`. |
 `GetLimenBasePlayerController()` | Cached Limen controller, or `nullptr`. |
 `GetLimenBasePlayerState()` (protected) | Cached Limen player state, or `nullptr`. |

### Teardown

The cached references are weak and are refreshed on the next controller change. The module does not deactivate the ability component on unpossession.

## Decoupling & Extension Points

 Extension Point | Purpose |
 :--- | :--- |
 `SetupAbilityComponent` | Protected virtual; grant or configure abilities once the component reports ready. |
 `QueueNotification` | Virtual; redirect notifications. |
 `SetCinematicMode` | Virtual; add server-side cinematic behavior. Call `Super`. |
 `Multicast_SetCinematicMode_Implementation` | Protected override for behavior on every machine. Call `Super` to keep the Limen HUD handling. |
 `AbilityComponent` | `EditAnywhere`, `BlueprintReadOnly`; editable on Blueprint subclasses. |
 `FObjectInitializer` | Subclasses can override default subobject classes. |

## Limitations & Edge Cases

* **Notifications are local.** `QueueNotification` needs the player's HUD. Calling it on a dedicated server, or on a listen server for a remote player, returns `false`.
* **Cinematic HUD state is not persistent.** `HideHUD` only hides the HUD's active widget once. A HUD widget rebuild during the cinematic (for example a pawn change) can show widgets again. Use `ALimenBaseHUD::ForceHUDState` if the HUD must stay hidden.
* **Cinematic mode needs a controller.** Without a player controller, `SetCinematicMode` has no visible effect.
* **Player state timing.** The cached player state is only refreshed on controller change, so it can stay `nullptr` on a client if it replicates later.
* **Ability delegate.** `OnAbilityComponentReady` is bound with `BindUObject`, so it is a single binding that the character claims.
* **Do not remove the ability component.** Controller change and possession dereference it without a check.

## Related

* [Quick Start: Character Base](limen-game-framework-quickstart-character-base.md)
* [HUD Widgets](limen-game-framework-system-hud-widgets.md)
* [Module Overview](limen-game-framework-overview.md)
