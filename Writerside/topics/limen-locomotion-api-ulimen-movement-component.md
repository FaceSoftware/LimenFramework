# ULimenMovementComponent

 | |
 :--- | :--- |
 **Module** | `LimenLocomotion` |
 **Header** | `#include "Components/LimenMovementComponent.h"` |
 **Inherits** | `UCharacterMovementComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenMovementComponent` extends Unreal character movement with selectable normal, slow-walk, and sprint speed modes; client-predicted replication of the selected walk mode; optional custom air strafing; configurable crouch jumping; and optional engine slope sliding for surfing. It is the movement-system entry point and can be installed as a character's movement component. Its step-audio and camera-shake neighbors do not depend on it; they read any pawn movement component.

The component owns the active `EWalkModifier`, the base walk speeds captured at play start, and the speed settings used by the modifier modes. Mode changes update both standing and crouched maximum speeds, then broadcast `OnWalkModifierChanged`. Sprint/slow-walk mode is captured into client saved moves and encoded in Unreal compressed custom flags; the air-strafing and surfing switches are separately replicated properties.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `SprintSpeed` | `float` | `800.f` | `EditDefaultsOnly, Category="Character Movement: Walking|Sprint"` | `MaxWalkSpeed` while sprinting. `SetMaxSprintSpeed` changes this value. |
| `CrouchSprintSpeed` | `float` | `400.f` | `EditDefaultsOnly, Category="Character Movement: Walking|Sprint"` | `MaxWalkSpeedCrouched` while sprinting. |
| `bSprintingEnabledByDefault` | `bool` | `false` | `EditDefaultsOnly, Category="Character Movement: Walking|Sprint", meta=(EditCondition="!bSlowWalkEnabledByDefault")` | Selects sprint as the initial mode at `BeginPlay`. If both default flags are true in C++, sprint wins because it is tested first. |
| `SlowWalkSpeed` | `float` | `100.f` | `EditDefaultsOnly, Category="Character Movement: Walking|Slow Walk"` | `MaxWalkSpeed` while slow walking. |
| `CrouchSlowWalkSpeed` | `float` | `50.f` | `EditDefaultsOnly, Category="Character Movement: Walking|Slow Walk"` | `MaxWalkSpeedCrouched` while slow walking. |
| `bSlowWalkEnabledByDefault` | `bool` | `false` | `EditDefaultsOnly, Category="Character Movement: Walking|Slow Walk", meta=(EditCondition="!bSprintingEnabledByDefault")` | Selects slow walk on play start only when sprint is not selected. |
| `bEnableAirStrafing` | `bool` | `true` | `EditDefaultsOnly, Category="Character Movement: Air Strafing", ReplicatedUsing=OnRep_EnableAirStrafing` | Enables the component's custom acceleration during falling. When enabled, built-in air control and falling braking are overridden; the original values are restored when disabled. |
| `AirAcceleration` | `float` | `10.f` | `EditDefaultsOnly, Category="Character Movement: Air Strafing"` | Multiplier used to compute custom air-strafe acceleration per second. |
| `MaxAirStrafeSpeed` | `float` | `30.f` | `EditDefaultsOnly, Category="Character Movement: Air Strafing"` | Caps the wish speed used by the custom falling acceleration. |
| `bLogCurrentSpeed` | `bool` | `false` | `EditDefaultsOnly, Category="Character Movement: Air Strafing"` | Emits horizontal speed through `LimenLog` on each authority tick when enabled. |
| `bAllowJumpingWhileCrouched` | `bool` | `true` | `EditDefaultsOnly, Category="Character Movement: Jumping / Falling"` | When true, `CanAttemptJump` accepts grounded or falling movement if `IsJumpAllowed()` is true. The character still validates jump execution. |
| `bEnableSurfing` | `bool` | `false` | `EditDefaultsOnly, Category="Character Movement: Surfing", Replicated` | Selects `UCharacterMovementComponent::ComputeSlideVector` when enabled; otherwise sliding uses `UPawnMovementComponent::ComputeSlideVector`. `HandleSlopeBoosting` always delegates to the character movement base. |
| `WalkMode` | `EWalkModifier` | `None` | Private C++ state | Current mode used by speed selection and prediction. It is initialized in the constructor and changed through `SetWalkModifier`. |
| `ReplicatedWalkMode` | `uint8` | `0` (`None`) | Private `UPROPERTY(ReplicatedUsing=OnRep_ReplicatedWalkMode)` | Replicated copy of `WalkMode` for simulated proxies; it is sent with `COND_SimulatedOnly`. |
| `MaxWalkSpeed_Cached` | `float` | `0.f` | Private C++ state | Captures `MaxWalkSpeed` when the mode first changes from `None` to a modifier; restored by the `None` mode. |
| `MaxWalkSpeedCrouched_Cached` | `float` | `0.f` | Private C++ state | Captures `MaxWalkSpeedCrouched` when the mode first changes from `None` to a modifier; restored by the `None` mode. |
| `AirControl_Original` | `float` | `0.f` | Private C++ state | Saves the original built-in air-control value before the custom air-strafing override. |
| `AirControlBoostMultiplier_Original` | `float` | `0.f` | Private C++ state | Saves the original air-control boost multiplier before the override. |
| `AirControlBoostVelocityThreshold_Original` | `float` | `0.f` | Private C++ state | Saves the original air-control boost velocity threshold before the override. |
| `BrakingDecelerationFalling_Original` | `float` | `0.f` | Private C++ state | Saves the original falling braking deceleration before the override. |
| `bAirStrafingOverrideApplied` | `bool` | `false` | Private C++ state | Tracks whether the original falling/air-control values have been replaced, preventing redundant setup. |
| `OnWalkModifierChanged` | `FWalkModifierUpdated` | Empty delegate | Public native delegate | Broadcast after a changed mode has been applied. See [the delegate API](limen-locomotion-api-fwalk-modifier-updated.md). |

## Functions

### `ULimenMovementComponent`
```cpp
explicit ULimenMovementComponent(const FObjectInitializer& InObjectInitializer);
```
* **Specifiers:** C++ only.
* **Parameters:** `InObjectInitializer` — forwarded to the character movement base.
* **Behavior:** Sets the default standing/crouched speeds, disables default sprint and slow walk, initializes walk mode to `None`, enables air strafing and crouch jumping, and disables speed logging and surfing.

### `GetLifetimeReplicatedProps`
```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** C++ override.
* **Parameters:** `OutLifetimeProps` — Unreal's lifetime replication list.
* **Behavior:** Calls the base implementation, then registers `bEnableAirStrafing` and `bEnableSurfing` with `COND_None` and `REPNOTIFY_OnChanged`, and `ReplicatedWalkMode` with `COND_SimulatedOnly` and `REPNOTIFY_OnChanged`; all three use push-model replication. Autonomous-client walk state is also recorded in saved moves and compressed flags.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override.
* **Behavior:** Sets up custom air strafing, chooses the initial mode (sprint before slow walk, otherwise none), applies that mode on non-simulated proxies, then calls `Super::BeginPlay()`. The unmodified speed values are cached by `SetWalkModifier` when it first leaves `None`, not directly in `BeginPlay`.

### `TickComponent`
```cpp
virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
```
* **Specifiers:** C++ override.
* **Parameters:** Standard component tick arguments.
* **Behavior:** Ticks the base movement component. If speed logging is enabled and the owner has authority, it logs `Velocity.Size2D()` under the `Speed` name.

### `GetPredictionData_Client`
```cpp
virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
```
* **Specifiers:** C++ override.
* **Returns:** The cached client prediction data, lazily allocated as `FNetworkPredictionData_Client_Limen` if none exists.
* **Behavior:** Uses a const cast to store the newly allocated prediction data in the inherited cache. The custom object allocates `FSavedMove_Limen` moves.

### `SetSprintMode`
```cpp
void SetSprintMode(const bool bEnabled);
```
* **Specifiers:** C++ only.
* **Parameters:** `bEnabled` — true selects `Sprint`; false selects `None`.
* **Behavior:** Calls `SetWalkModifier`. Disabling sprint does not restore a prior slow-walk selection; it selects the unmodified mode.

### `IsSprinting`
```cpp
bool IsSprinting() const;
```
* **Specifiers:** C++ only.
* **Returns:** True only when the component is walking and its stored mode is `Sprint`; false in other movement modes.

### `SetSlowWalkMode`
```cpp
void SetSlowWalkMode(const bool bEnabled);
```
* **Specifiers:** C++ only.
* **Parameters:** `bEnabled` — true selects `SlowWalk`; false selects `None`.
* **Behavior:** Calls `SetWalkModifier`; disabling slow walk does not restore a previous sprint mode.

### `IsSlowWalking`
```cpp
bool IsSlowWalking() const;
```
* **Specifiers:** C++ only.
* **Returns:** True only if movement is on the ground and the stored mode is `SlowWalk`.

### `SetWalkModifier`
```cpp
void SetWalkModifier(EWalkModifier NewModifier);
```
* **Specifiers:** C++ only.
* **Parameters:** `NewModifier` — one of `None`, `SlowWalk`, or `Sprint`.
* **Behavior:** Returns without side effects if the requested mode matches the current mode. Otherwise stores the mode and calls `OnWalkModeChanged` to apply the standing and crouched speeds and broadcast the event.

### `GetWalkModifier`
```cpp
EWalkModifier GetWalkModifier() const;
```
* **Specifiers:** C++ only.
* **Returns:** The stored walk mode, whether or not its current movement mode qualifies for `IsSprinting` or `IsSlowWalking`.

### `SetMaxSprintSpeed`
```cpp
void SetMaxSprintSpeed(const float NewSpeed);
```
* **Specifiers:** C++ only.
* **Parameters:** `NewSpeed` — value assigned to `SprintSpeed`; there is no range validation.
* **Behavior:** Changes the `SprintSpeed` setting only. It does not update the active `MaxWalkSpeed` immediately; that value is next assigned when the walk mode changes to sprint.

### `GetMaxSprintSpeed`
```cpp
float GetMaxSprintSpeed() const;
```
* **Specifiers:** C++ only.
* **Returns:** The current `SprintSpeed` setting.

### `SetCrouchSprintSpeed`
```cpp
void SetCrouchSprintSpeed(const float NewSpeed);
```
* **Specifiers:** C++ only.
* **Parameters:** `NewSpeed` — value assigned to `CrouchSprintSpeed`; there is no range validation.
* **Behavior:** Changes the `CrouchSprintSpeed` setting only. It does not update the active `MaxWalkSpeedCrouched` immediately; that value is next assigned when the walk mode changes to sprint.

### `GetCrouchSprintSpeed`
```cpp
float GetCrouchSprintSpeed() const;
```
* **Specifiers:** C++ only.
* **Returns:** The current `CrouchSprintSpeed` setting.

### `SetAllowAirStrafing`
```cpp
void SetAllowAirStrafing(const bool bAllow);
```
* **Specifiers:** C++ only.
* **Parameters:** `bAllow` — assigned to the replicated `bEnableAirStrafing` flag.
* **Behavior:** Changes the flag, marks it dirty for push-model replication, then calls the private setup helper to apply the override immediately or restore the captured engine values.

### `SetAllowSurfing`
```cpp
void SetAllowSurfing(const bool bAllow);
```
* **Specifiers:** C++ only.
* **Parameters:** `bAllow` — assigned to the replicated surfing flag.
* **Behavior:** Changes `bEnableSurfing` and marks it dirty for push-model replication.

### `UpdateFromCompressedFlags`
```cpp
virtual void UpdateFromCompressedFlags(uint8 Flags) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `Flags` — compressed character movement flags.
* **Behavior:** Calls the base method, maps `FLAG_Custom_0` to sprint and `FLAG_Custom_1` to slow walk, and otherwise selects none. If both custom bits are set, sprint takes precedence.

### `PhysFalling`
```cpp
virtual void PhysFalling(float DeltaTime, int32 Iterations) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `DeltaTime` and `Iterations` — the current falling simulation step.
* **Behavior:** Runs base falling physics, then invokes `PhysAirStrafing` using the resulting state.

### `PhysAirStrafing`
```cpp
virtual void PhysAirStrafing(float DeltaTime, const int32 Iterations);
```
* **Specifiers:** C++ virtual.
* **Parameters:** `DeltaTime` — step duration; `Iterations` — current simulation iteration.
* **Behavior:** Does nothing when air strafing is disabled or the iteration count reaches `MaxSimulationIterations`. Otherwise it normalizes `Acceleration` as the wish direction, caps wish speed at `MaxAirStrafeSpeed`, computes acceleration toward the unused wish speed, and adds only its horizontal components to `Velocity`.

### `CanAttemptJump`
```cpp
virtual bool CanAttemptJump() const override;
```
* **Specifiers:** C++ override.
* **Returns:** The base result when crouch jumping is disabled; otherwise `IsJumpAllowed() && (IsMovingOnGround() || IsFalling())`.
* **Behavior:** The falling allowance supports double-jump/non-zero jump-hold cases as noted in the implementation; character-level jump validation still applies.

### `ComputeSlideVector`
```cpp
virtual FVector ComputeSlideVector(const FVector& Delta, const float Time, const FVector& Normal, const FHitResult& Hit) const override;
```
* **Specifiers:** C++ override.
* **Parameters:** Standard movement slide inputs.
* **Returns:** The character movement base slide vector when surfing is enabled; otherwise the `UPawnMovementComponent` slide vector.

### `HandleSlopeBoosting`
```cpp
virtual FVector HandleSlopeBoosting(const FVector& SlideResult, const FVector& Delta, const float Time, const FVector& Normal, const FHitResult& Hit) const override;
```
* **Specifiers:** C++ override.
* **Parameters:** Standard slope-boost inputs.
* **Returns:** The result from `Super::HandleSlopeBoosting`.
* **Behavior:** Delegates directly to the base implementation without additional checks or state changes.

### `OnWalkModeChanged`
```cpp
virtual void OnWalkModeChanged(EWalkModifier NewMode);
```
* **Specifiers:** C++ virtual extension point.
* **Parameters:** `NewMode` — the mode just stored by `SetWalkModifier`.
* **Behavior:** Asserts that the argument equals stored state; restores cached speeds for none, applies configured slow-walk or sprint speeds otherwise, and broadcasts `OnWalkModifierChanged` after applying speeds.

### `SetupAirStrafing`
```cpp
void SetupAirStrafing();
```
* **Specifiers:** Private C++ helper.
* **Behavior:** Does nothing if the requested state already matches the applied state. When enabling, stores the current `AirControl`, `AirControlBoostMultiplier`, `AirControlBoostVelocityThreshold`, and `BrakingDecelerationFalling`, then zeros them. When disabling, restores those stored values. `BeginPlay`, `SetAllowAirStrafing`, and the air-strafing replication callback invoke this helper.

### `OnRep_EnableAirStrafing`
```cpp
UFUNCTION()
void OnRep_EnableAirStrafing();
```
* **Specifiers:** `UFUNCTION()`; protected replication callback.
* **Behavior:** Calls `SetupAirStrafing` after the replicated air-strafing value changes.

### `OnRep_ReplicatedWalkMode`
```cpp
UFUNCTION()
void OnRep_ReplicatedWalkMode();
```
* **Specifiers:** `UFUNCTION()`; protected replication callback.
* **Behavior:** Casts the replicated byte to `EWalkModifier` and applies it with `SetWalkModifier` on simulated proxies.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnWalkModifierChanged` | `FWalkModifierUpdated(const EWalkModifier NewModifier)` | From `OnWalkModeChanged` after a non-duplicate mode change applies new speeds. |

## Lifecycle & Usage Notes

The component's normal-speed baseline is cached on the first transition from `None` to `SlowWalk` or `Sprint`; the mode must later transition back to `None` to restore those cached values. Prefer `SetWalkModifier` when switching between modes rather than toggling sprint and slow walk independently. Air strafing and surfing are replicated settings; walk-mode prediction uses saved moves and compressed flags, while the replicated mode byte updates simulated proxies.

```cpp
if (ULimenMovementComponent* Movement = Cast<ULimenMovementComponent>(GetCharacterMovement()))
{
    Movement->SetWalkModifier(ULimenMovementComponent::EWalkModifier::Sprint);
}
```

## Related
* [Movement System](limen-locomotion-system-movement.md)
* [Movement Quick Start](limen-locomotion-quickstart-movement.md)
* [Walk Modifier Enum](limen-locomotion-api-ewalk-modifier.md)
* [Walk Modifier Delegate](limen-locomotion-api-fwalk-modifier-updated.md)
* [Saved Move](limen-locomotion-api-fsaved-move-limen.md)
* [Client Prediction Data](limen-locomotion-api-fnetwork-prediction-data-client-limen.md)