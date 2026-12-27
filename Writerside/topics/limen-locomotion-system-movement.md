# Movement

 | |
 :--- | :--- |
 **Module** | `LimenLocomotion` |
 **Entry Point** | `ULimenMovementComponent` |
 **Dependencies** | `Engine`, `NetCore`, `AIModule`, `LimenCore` |

## Overview & Problem Solved

`ULimenMovementComponent` extends `UCharacterMovementComponent` with features the stock component does not provide:

- A **walk modifier** (`None`, `SlowWalk`, `Sprint`) that swaps the maximum walk speeds and travels inside the engine's client prediction moves.
- **Air strafing** in the style of Quake and Source, replacing the engine's air control.
- **Jumping while crouched**.
- A **surfing** switch that selects which slide vector calculation is used. Read **Limitations & Edge Cases** below before turning it on.

Use it for any `ACharacter` that needs sprinting or slow walking that the server agrees with. Setting `MaxWalkSpeed` yourself on the owning client is not predicted and leads to server corrections.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenMovementComponent`](limen-locomotion-api-ulimen-movement-component.md) | Holds the walk modifier and speeds, and overrides falling, jumping and sliding. |
 [`ULimenMovementComponent::EWalkModifier`](limen-locomotion-api-ewalk-modifier.md) | `None`, `SlowWalk` or `Sprint`. Only one is active at a time. |
 `OnWalkModifierChanged` ([`FWalkModifierUpdated`](limen-locomotion-api-fwalk-modifier-updated.md)) | Native multicast delegate with the new modifier. C++ only. |
 `ReplicatedWalkMode` | Private `uint8` mirror of the modifier, replicated to simulated proxies only. |
 [`FSavedMove_Limen`](limen-locomotion-api-fsaved-move-limen.md) | Saved move that records the modifier and packs it into compressed flags. |
 [`FNetworkPredictionData_Client_Limen`](limen-locomotion-api-fnetwork-prediction-data-client-limen.md) | Allocates `FSavedMove_Limen` instances. |
 [`ULimenBTTask_SetFastMovement`](limen-locomotion-api-ulimen-bt-task-set-fast-movement.md) | Behavior Tree task that turns sprint on or off for the controlled AI pawn. |

`ULimenMovementComponent` replaces the character's default movement component through `FObjectInitializer::SetDefaultSubobjectClass`. Although the class is marked `BlueprintSpawnableComponent`, adding it as an extra component does not make `ACharacter` use it.

None of the walk modifier functions are `UFUNCTION`s, so Blueprint graphs cannot call them or bind to the delegate. The Behavior Tree task is the only asset-level way to toggle sprint.

## Lifecycle & Data Flow

### Initialization

The constructor makes the component replicated (`SetIsReplicatedByDefault(true)`), starts in `None` and sets these defaults:

 Setting | Default | Editable in Defaults |
 :--- | :--- | :--- |
 `MaxWalkSpeed` | `400` | Yes (engine property) |
 `SprintSpeed` | `800` | Yes |
 `SlowWalkSpeed` | `100` | Yes |
 `MaxWalkSpeedCrouched` | `200` | Yes (engine property) |
 `CrouchSprintSpeed` | `400` | Yes |
 `CrouchSlowWalkSpeed` | `50` | Yes |
 `bSprintingEnabledByDefault` | `false` | Yes |
 `bSlowWalkEnabledByDefault` | `false` | Yes |
 `bEnableAirStrafing` | `true` | Yes, replicated |
 `AirAcceleration` | `10` | Yes |
 `MaxAirStrafeSpeed` | `30` | Yes |
 `bAllowJumpingWhileCrouched` | `true` | Yes |
 `bEnableSurfing` | `false` | Yes, replicated |
 `bLogCurrentSpeed` | `false` | Yes |

`BeginPlay` then runs in this order:

1. Calls `SetupAirStrafing`, which applies the air control override if `bEnableAirStrafing` is set.
2. Unless the owner is a simulated proxy, applies the initial modifier. `bSprintingEnabledByDefault` wins over `bSlowWalkEnabledByDefault`. Simulated proxies take the modifier from replication.
3. Calls `Super::BeginPlay()`.

Step 2 also applies `None` when neither default flag is set, so a modifier set before `BeginPlay` is replaced. The delegate only fires when the modifier changes, so starting in `None` from `None` broadcasts nothing.

### Runtime Execution

**Changing the modifier**

`SetSprintMode(bool)` and `SetSlowWalkMode(bool)` both call `SetWalkModifier`. Passing `false` to either one selects `None`, so `SetSlowWalkMode(false)` also cancels a sprint.

`SetWalkModifier` returns early if the value is unchanged. Otherwise it:

1. If the current modifier is `None`, caches `MaxWalkSpeed` and `MaxWalkSpeedCrouched` as the baseline.
2. Stores the new modifier.
3. On the authority, copies it to `ReplicatedWalkMode` and marks that property dirty.
4. Calls the virtual `OnWalkModeChanged`, which writes the speeds and then broadcasts `OnWalkModifierChanged`.

 Modifier | `MaxWalkSpeed` | `MaxWalkSpeedCrouched` |
 :--- | :--- | :--- |
 `None` | Cached baseline | Cached baseline |
 `SlowWalk` | `SlowWalkSpeed` | `CrouchSlowWalkSpeed` |
 `Sprint` | `SprintSpeed` | `CrouchSprintSpeed` |

**Queries**

* `IsSprinting()` returns `IsWalking() && modifier == Sprint`, so it is `false` in the air.
* `IsSlowWalking()` returns `IsMovingOnGround() && modifier == SlowWalk`.
* `GetWalkModifier()` returns the stored value regardless of movement mode.

The queries also reflect the modifier on simulated proxies once it has replicated.

`SetMaxSprintSpeed` and `SetCrouchSprintSpeed` store absolute speeds (the `.cpp` parameter is named `Multiplier`, but nothing is multiplied). A new value takes effect the next time the modifier changes to `Sprint`, not while already sprinting. There are no setters for the slow walk speeds.

**Network prediction**

1. The owning client changes the modifier locally.
2. `FSavedMove_Limen::SetMoveFor` records it. `GetCompressedFlags` sets `FLAG_Custom_0` for `Sprint` or `FLAG_Custom_1` for `SlowWalk`.
3. On the server, `UpdateFromCompressedFlags` decodes the bits and calls `SetWalkModifier`. `Sprint` wins if both bits are set, and no bits means `None`.
4. When the client replays moves after a correction, `PrepMoveFor` restores each move's modifier, which can broadcast the delegate during replay.
5. Moves with different modifiers are never combined.

`GetPredictionData_Client` creates the prediction data on first use.

**Replication to other clients**

The server's `ReplicatedWalkMode` is sent with `COND_SimulatedOnly` using push model replication. On each simulated proxy, `OnRep_ReplicatedWalkMode` calls `SetWalkModifier`, which applies the speeds and broadcasts the delegate there too. The owning client is skipped because it predicts its own value.

**Air control override**

`SetupAirStrafing` runs from `BeginPlay`, `SetAllowAirStrafing` and `OnRep_EnableAirStrafing`. It does nothing if the override already matches `bEnableAirStrafing`.

* **Applying** saves `AirControl`, `AirControlBoostMultiplier`, `AirControlBoostVelocityThreshold` and `BrakingDecelerationFalling`, then sets all four to zero.
* **Removing** writes the four saved values back.

`bEnableAirStrafing` and `bEnableSurfing` replicate to all clients with push model replication.

**Air strafing**

`PhysFalling` runs the engine's falling physics and then `PhysAirStrafing`, which:

1. Returns if air strafing is disabled or `Iterations >= MaxSimulationIterations`.
2. Takes the wish direction from the normalized `Acceleration`, and the wish speed as `min(Acceleration length, MaxAirStrafeSpeed)`.
3. Computes `AddSpeed = WishSpeed - dot(Velocity, WishDirection)` and returns if it is not positive.
4. Adds `min(Acceleration length * AirAcceleration * DeltaTime, AddSpeed)` along the horizontal wish direction.

`MaxAirStrafeSpeed` therefore caps the speed **along the wish direction**, not the total horizontal speed. Turning while strafing keeps the projection low and lets total speed keep growing. When the input opposes the velocity, `AddSpeed` is large and a single frame can change the velocity by much more than `MaxAirStrafeSpeed`.

**Jumping**

With `bAllowJumpingWhileCrouched`, `CanAttemptJump` returns `IsJumpAllowed() && (IsMovingOnGround() || IsFalling())`, dropping the engine's crouch check. `ACharacter::CanJumpInternal_Implementation` also rejects crouched characters, so your character class must override it as well. Without the flag, the engine behavior applies.

**Surfing and sliding**

`ComputeSlideVector` calls the `UCharacterMovementComponent` version when `bEnableSurfing` is set, and the simpler `UPawnMovementComponent` version otherwise. Both slide along the surface. The difference is that the character version also calls `HandleSlopeBoosting` while falling, which limits upward boosting from slopes. The simpler version skips that step.

This means `bEnableSurfing = true` gives the stock engine slide behavior, and the default `false` removes the engine's slope boost limit. The `HandleSlopeBoosting` override only calls `Super`.

**Speed logging**

With `bLogCurrentSpeed`, the authority logs the 2D speed every tick through `LimenLog`, using the on-screen message key `Speed`.

**Behavior Tree task**

`ULimenBTTask_SetFastMovement` has one `EditAnywhere` property, `Activate` (`FValueOrBBKey_Bool`), which is either a literal or a blackboard key. `ExecuteTask` finishes immediately:

1. Returns the parent result if `Super::ExecuteTask` does not succeed.
2. Fails if the Behavior Tree component's owner is not an `AAIController`, the controller has no pawn, or the pawn has no `ULimenMovementComponent`.
3. Calls `SetSprintMode` with the resolved value and succeeds.

The task does not restore the previous modifier. Add a second task with `Activate` set to `false` to stop sprinting.

### Teardown

The component overrides no teardown functions and binds to nothing outside itself. Listeners on `OnWalkModifierChanged` should use `AddUObject` or another weakly bound form, or remove their handle.

## Decoupling & Extension Points

 Extension Point | Purpose |
 :--- | :--- |
 `OnWalkModifierChanged` | React to modifier changes, for example stamina, animation or field of view. |
 `OnWalkModeChanged` | Protected virtual. Overrides must call `Super`, which applies the speeds and broadcasts. |
 `PhysAirStrafing` | Protected virtual. Replace the air strafe formula. |
 `UpdateFromCompressedFlags` | Protected virtual. Change how the server accepts a requested modifier. |
 `CanAttemptJump`, `ComputeSlideVector`, `HandleSlopeBoosting` | Further engine overrides a subclass can refine. |
 `FSavedMove_Limen` | Derive from it to predict more state. `FLAG_Custom_0` and `FLAG_Custom_1` are taken, leaving `FLAG_Custom_2` and `FLAG_Custom_3`. A subclass also needs its own prediction data and `GetPredictionData_Client` override. |

## Limitations & Edge Cases

* **The client decides.** The server applies whatever the incoming flags say, with no stamina or permission check. A server-side `SetSprintMode` on a remotely controlled player is overwritten by the next move, and the owning client is never told about it. Server-driven AI pawns are not affected.
* **Replay can drop a fresh change.** The component does not preserve the current modifier around a correction replay, so afterwards it holds the last replayed move's value.
* **Speed writes during a modifier are lost.** The baseline is captured when leaving `None`. A `MaxWalkSpeed` or `MaxWalkSpeedCrouched` value written while sprinting or slow walking is overwritten by the next modifier change.
* **Speeds are not replicated.** `SetMaxSprintSpeed`, `SetCrouchSprintSpeed` and direct speed writes must be made on the owning client and the server alike, or the server corrects the client.
* **Air control writes during air strafing are lost.** Disabling strafing restores the values saved when the override was applied.
* **Air strafing also runs on the landing tick.** `PhysAirStrafing` does not check that the character is still falling after `Super::PhysFalling` returns.
* **Server authority for settings.** Call `SetAllowAirStrafing` and `SetAllowSurfing` on the server. The setters do not check authority, so a client call only changes that client.

<!-- TODO: verify that a correction replay can revert a modifier change made after the last saved move (ClientUpdatePositionAfterServerUpdate is not overridden) -->
<!-- TODO: verify the intended meaning of bEnableSurfing; false skips the engine's slope boost limit, while the header comment says it skips slope sliding entirely -->

## Related

* [Quick Start: Movement](limen-locomotion-quickstart-movement.md)
* [Step Audio](limen-locomotion-system-step-audio.md)
* [Camera Shake](limen-locomotion-system-camera-shake.md)
* [Module Overview](limen-locomotion-overview.md)
