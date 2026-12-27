# Abilities

| | |
| :--- | :--- |
| **Module** | `LimenAbilitySystem` |
| **Entry Point** | `ULimenActiveAbility` / `ULimenPassiveAbility`, created by `ULimenAbilityComponent` |
| **Dependencies** | `Core`, `CoreUObject`, `Engine`, `NetCore`, `LimenStorage` |

## Overview & Problem Solved

An ability is a unit of behavior that belongs to an actor but lives outside the actor's class. It has its own owner reference, world, tick, and RPC routing, so you can write sprinting, dashing, or a regeneration aura once and add it to any actor that has a `ULimenAbilityComponent`.

* Use `ULimenActiveAbility` for behavior that something requests: it adds activate and deactivate calls, an activation delay, a cooldown, enable and disable, and events.
* Use `ULimenPassiveAbility` for behavior that just runs while the actor has it. You implement it in `Initialize`, `Deinitialize`, and `Tick`.

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ULimenAbilityBase`](limen-ability-system-api-ulimen-ability-base.md) | Abstract base. A `ULimenStorageItem` and `FTickableGameObject` with owner lifecycle and RPC routing. |
| [`ULimenActiveAbility`](limen-ability-system-api-ulimen-active-ability.md) | Abstract. Requested activation, delay, one-shot or sustained mode, cooldown, events. Replicates its active state. |
| [`ULimenPassiveAbility`](limen-ability-system-api-ulimen-passive-ability.md) | Abstract marker class. It adds no members or behavior to the base. |
| [`ULimenVariableMovementAbility`](limen-ability-system-api-ulimen-variable-movement-ability.md) | Concrete sprint ability that changes movement speeds and drains stamina. |
| [`ILimenAttackAbilityInterface`](limen-ability-system-api-ilimen-attack-ability-interface.md) | Pure-virtual contract with `GetAbilityDamage()` and `GetAbilityRange()`. Nothing in this module implements or calls it. |

`ULimenStorageItem` comes from the `LimenStorage` module and supplies the `DevelopmentName` that `GetAbility` can filter by.

<!-- TODO: verify ULimenStorageItem's other behavior and whether it makes ability classes Blueprintable -->

## Lifecycle & Data Flow

### 1. Construction and initialization

* The component creates the object with itself as outer. It is not tickable at construction. `PostInitProperties` switches non-CDO instances to conditional ticking.
* `Initialize(Owner)` stores a weak owner pointer, finds the owner's `ULimenAbilityComponent`, clears the forced-deactivation flag, and marks the ability initialized. A `null` owner hits a `check`.
* `GetWorld()` returns the **owner's** world, or `nullptr` before initialization.
* An ability ticks only while initialized. It does not tick when the game is paused or in the editor. Subclasses can override `Tick`, but the functions that control the tick policy are `final`.

`ULimenActiveAbility::Initialize` first deinitializes an already initialized ability. It then sets it inactive, restores `bStartEnabled`, and clears any cooldown.

### 2. Activation

`ActivateAbility(Controller, Pawn)`:

1. Returns if the ability is not initialized or has no owner or world.
2. Asserts that the owner has authority.
3. Returns unless `CanActivateAbility()` is `true`: initialized, with an owner and world, enabled, not on cooldown, and not active.
4. Sets the ability active.
5. Runs the activation now, or after `AbilityActivationDelay` seconds on a world timer. The controller and pawn are held weakly, so they can be `null` when the delayed activation runs.

The activation step then:

1. Returns if the ability was cancelled or deinitialized in the meantime.
2. For a one-shot ability (`bIsOneShot`), clears the active state and starts the cooldown.
3. Calls the virtual `AbilityActivated`.
4. Calls the Blueprint event `BP_OnAbilityActivated`.
5. Sends a reliable multicast that broadcasts `OnAbilityActivated(this)`.

Steps 4 and 5 are skipped if the ability is deinitialized by the step before.

### 3. Deactivation and cooldown

`DeactivateAbility(Controller, Pawn)` returns unless the ability is initialized and `CanDeactivateAbility()` is `true` (by default: active). It asserts authority, clears the active state and any pending delayed activation, starts the cooldown, calls `AbilityCancelled`, and multicasts `OnAbilityDeactivated(this)`.

* Cancelling during the activation delay starts the cooldown and calls `AbilityCancelled` even though `AbilityActivated` never ran.
* A one-shot ability is inactive right after it runs, so it never raises `OnAbilityDeactivated` unless it is cancelled during its delay.
* A cooldown of zero or less finishes immediately. Otherwise a world timer ends it. A subclass can end it early with `SetCooldownOver()`.

### 4. Forced deactivation, disable, and teardown

* `ULimenActiveAbility::ForceDeactivateAbility()` does nothing unless the ability is initialized and active. Otherwise it sets the flag read by `ShouldForcefullyDeactivate()`, asserts authority, and deactivates **without** consulting `CanDeactivateAbility()`. The cooldown starts, `AbilityCancelled` runs, and the deactivation is multicast.
* `Disable()` clears the enabled state and forces deactivation. `Enable()` sets it again. Neither is replicated.
* `Deinitialize()` forces deactivation on the server, clears both timers, resets the state, and releases the owner. Cooldowns do not survive it.

On the base class, `ForceDeactivateAbility()` only sets the flag. It does not stop `Tick`, and nothing in this module reads the flag. A passive ability that must react has to override the function.

The flag is cleared only by `Initialize` and `Deinitialize`. After a forced deactivation, for example `Disable()` followed by `Enable()`, `ShouldForcefullyDeactivate()` keeps returning `true`, even while the ability is active again.

<!-- BUG: bShouldForcefullyDeactivate is not cleared by Enable or by a new activation -->

### 5. Networking

Ability objects report `IsSupportedForNetworking() == true` and route RPCs through the owning actor's net driver, so subclasses can declare their own `UFUNCTION(Server/Client/NetMulticast)` functions. The ownership rules of the actor apply to server RPCs. The component registers each ability it creates as a replicated subobject, both at activation and in `AddAbility`.

`GetFunctionCallspace` decides where a call runs from `NetDriver->IsServer()` only:

* Without a net driver (standalone), a `Server` RPC is treated as remote. `CallRemoteFunction` then finds no driver, so **the function never runs**.
* On a server, a `Client` RPC is always treated as remote, so it does not run locally for a listen-server host's own pawn.

`ULimenAttributeBase` has the same routing.

<!-- BUG: Ability and attribute GetFunctionCallspace drops Server RPCs in standalone and does not run Client RPCs locally for a listen-server host -->

| Item | Reaches clients? |
| :--- | :--- |
| `OnAbilityActivated`, `OnAbilityDeactivated` | Yes, through reliable multicasts. |
| `IsActive()` | Yes. `bIsActive` is a replicated, push-model property. |
| Enabled state and cooldown | No. |
| `AbilityActivated`, `AbilityCancelled`, `Tick` | No. They run on the server. |
| `BP_OnAbilityActivated` | Remote clients never receive it. It is called from the server-side activation path only. |

`BP_OnAbilityActivated` is declared `BlueprintCosmetic`. <!-- TODO: verify whether it runs on a dedicated server, given the class's custom GetFunctionCallspace -->

Client instances are never initialized. There, `CanActivateAbility()` and `CanDeactivateAbility()` are `false`, `IsOnCooldown()` is `false`, `GetRemainingCooldownTime()` is `0`, and `IsEnabled()` stays at its construction value of `true`. A one-shot ability without a delay turns active and inactive in the same call, so clients should use the event, not `IsActive()`, to detect it.

### Sprint ability

`ULimenVariableMovementAbility` defaults:

| Property (`EditDefaultsOnly`) | Default |
| :--- | :--- |
| `SprintSpeed` / `CrouchSprintSpeed` | `800` / `300` |
| `WalkSpeed` / `CrouchWalkSpeed` | `400` / `200` |
| `SprintStaminaDrainRate` (per second) | `13` |
| `AbilityCooldown` | `0` |

* **Initialize:** finds the owner's `UCharacterMovementComponent`. If there is one, forces `MOVE_Walking` and applies the walk speeds. Looks up the first `ULimenStaminaAttribute` on the ability component, if there is a component.
* **Can activate:** the base rules, a movement component, stamina not empty (if a stamina attribute exists), and a non-zero last update velocity. You cannot start sprinting while standing still.
* **Activated:** records that sprinting is wanted. The next `Tick` applies the sprint speeds.
* **Tick:** while active and sprinting, subtracts `SprintStaminaDrainRate * DeltaTime` from stamina. If stamina is empty, it calls `DeactivateAbility(nullptr, nullptr)`, restores the walk speeds, and returns.
* **Cancelled:** clears the request and restores the walk speeds at once. This covers manual and forced deactivation, including teardown.

Things to plan for:

* The drain continues while the character stands still, until the ability is deactivated.
* `ULimenStaminaAttribute` recharges at 5 per second with a zero recharge delay, so it also recharges while you sprint. With the defaults the net drain is about 8 per second.
* The stamina pointer is looked up only in `Initialize`. A stamina attribute added later is not used. If you destroy only the attributes, the ability keeps the old, deinitialized object, which ignores the drain.
* Without a stamina attribute, sprinting is unlimited.

The speeds are changed only on the server. `UCharacterMovementComponent` does not replicate `MaxWalkSpeed`, so a remote owning client keeps predicting with its old speed and receives movement corrections.

## Decoupling & Extension Points

| Hook | Purpose |
| :--- | :--- |
| `Initialize`, `Deinitialize`, `Tick` | Set up, clean up, and update any ability. Call `Super`. |
| `AbilityActivated`, `AbilityCancelled` | Implement the effect of an active ability (`protected`, C++). |
| `BP_OnAbilityActivated` | Blueprint implementation of the activation, on the server side. |
| `CanActivateAbility`, `CanDeactivateAbility` | Add costs and conditions. Both are virtual C++ functions that are `BlueprintCallable`. |
| `Enable`, `Disable`, `ForceDeactivateAbility` | Virtual controls for external systems. |
| `OnAbilityActivated`, `OnAbilityDeactivated` | `BlueprintAssignable` events for UI, audio, and effects. |
| `ILimenAttackAbilityInterface` | Lets game code query damage and range without knowing the class. It is `NotBlueprintable`, so implement it in C++. |

`EditDefaultsOnly` tuning on active abilities: `AbilityCooldown` (also `BlueprintReadOnly`), `AbilityActivationDelay`, `bIsOneShot`, and `bStartEnabled` (default `true`).

`GetOwner()`, `GetOwner<T>()`, and `GetOwnerAbilityComponent()` are `protected` accessors for subclasses.

## Limitations & Edge Cases

* The module has no input binding and no server RPC for activation.
* `Deinitialize` can run twice on the same object, for example during the component's `EndPlay`. The second time, `GetOwner()` is `null`. Write overrides that tolerate this.
* Calling `DeactivateAbility` from inside `AbilityActivated` on a sustained ability multicasts "deactivated" before "activated".
* The `Controller` and `Pawn` multicast parameters are not forwarded to the delegates.
* The tick order between abilities and attributes is not defined by this module.
* Each ability is a separate tickable object, even if it does not override `Tick`.

## Related

* [Quick Start: Abilities](limen-ability-system-quickstart-abilities.md)
* [Module Overview](limen-ability-system-overview.md)
