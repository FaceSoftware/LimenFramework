# ULimenActiveAbility

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "Abilities/LimenActiveAbility.h"` |
 **Inherits** | `ULimenAbilityBase` |
 **Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`ULimenActiveAbility` adds an explicit enable/activate/deactivate state machine to `ULimenAbilityBase`. It gates activation on initialization, owner/world validity, enabled state, cooldown, and current activity; a configurable delay can separate the activation request from the effect. Derived abilities implement their gameplay effect in `AbilityActivated` and cancellation cleanup in `AbilityCancelled`.

Activation and deactivation are authority-only: both public request methods return without changing state when prerequisites fail and check that the owner has authority. Successful state notifications are multicast to clients, where the dynamic delegates fire. This class is independent of Unreal's Gameplay Ability System.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `AbilityCooldown` | `float` | `0.f` | `EditDefaultsOnly, BlueprintReadOnly, ClampMin="0"` | Cooldown duration in seconds. A zero or negative value completes immediately rather than starting a timer. |
 `AbilityActivationDelay` | `float` | `0.f` | `EditDefaultsOnly, ClampMin="0"` | Delay in seconds between accepted activation and the activation wrapper; non-positive values activate immediately. |
 `bIsOneShot` | `bool` | `false` | `EditDefaultsOnly` | If true, activation starts a cooldown immediately and does not leave `bIsActive` set after the activation wrapper. |
 `bStartEnabled` | `bool` | `true` | `EditDefaultsOnly` | Enabled state restored on each `Initialize`. |

## Functions

### `ULimenActiveAbility`

```cpp
ULimenActiveAbility();
```
* **Specifiers:** `C++ only`
* **Behavior:** Sets cooldown and activation delay to zero, one-shot false, start-enabled true, and initial active/cooldown/enabled state to inactive, cooldown-over, and enabled.

### `GetLifetimeReplicatedProps`

```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** `C++ only`
* **Behavior:** Calls the superclass and registers `bIsActive` for replication with `REPNOTIFY_OnChanged` and push-model parameters. Cooldown and enabled state are not registered here.

### `Initialize`

```cpp
virtual void Initialize(AActor* InOwner) override;
```
* **Specifiers:** `C++ only`
* **Parameters:** `InOwner` is passed to the base initializer.
* **Behavior:** Deinitializes an already initialized instance first, then initializes the base and resets active state, enabled state from `bStartEnabled`, and cooldown availability.

### `Deinitialize`

```cpp
virtual void Deinitialize(AActor* InOwner) override;
```
* **Specifiers:** `C++ only`
* **Behavior:** On an initialized authoritative owner, requests forced deactivation; clears activation and cooldown timers when a world exists; resets active/enabled/cooldown flags; then deinitializes the base. The owner argument is forwarded to the base.

### `ForceDeactivateAbility`

```cpp
virtual void ForceDeactivateAbility() override;
```
* **Specifiers:** `C++ only`
* **Behavior:** Does nothing unless initialized and active. Otherwise marks forced deactivation through the base and calls `DeactivateAbility(nullptr, nullptr)`; the null controller and pawn are intentional for forced shutdown.

### `Enable`

```cpp
virtual void Enable();
```
* **Specifiers:** `C++ only`
* **Behavior:** Sets the enabled flag. It does not activate the ability or clear cooldown.

### `Disable`

```cpp
virtual void Disable();
```
* **Specifiers:** `C++ only`
* **Behavior:** Clears the enabled flag and requests forced deactivation, which stops an active initialized ability.

### `ActivateAbility`

```cpp
void ActivateAbility(AController* Controller, APawn* Pawn);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Abilities")`
* **Parameters:** `Controller` and `Pawn` identify the activation context; the implementation does not validate them for null.
* **Behavior:** Returns if the ability, owner, or world is unavailable; asserts owner authority and checks `CanActivateAbility()`. On acceptance, marks active and either runs the activation wrapper immediately or schedules it after `AbilityActivationDelay` using weak controller/pawn references.

### `DeactivateAbility`

```cpp
void DeactivateAbility(AController* Controller, APawn* Pawn);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Abilities")`
* **Parameters:** Controller and pawn context passed to cancellation hooks and the multicast.
* **Behavior:** Returns if uninitialized or owner/world is missing; asserts authority and checks `CanDeactivateAbility()`. On success, clears active state and a pending activation timer, starts cooldown if applicable, calls `AbilityCancelled`, then multicasts deactivation.

### `CanActivateAbility`

```cpp
virtual bool CanActivateAbility() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Abilities")`
* **Returns:** True only when initialized with a valid owner and world, enabled, not on cooldown, and not already active. Override to add ability-specific conditions.

### `CanDeactivateAbility`

```cpp
virtual bool CanDeactivateAbility() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Abilities")`
* **Returns:** True only when active and initialized. Override to add deactivation restrictions.

### `GetFullCooldownTime`

```cpp
float GetFullCooldownTime() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Abilities")`
* **Returns:** The configured `AbilityCooldown`, independent of timer progress.

### `GetRemainingCooldownTime`

```cpp
float GetRemainingCooldownTime() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Abilities")`
* **Returns:** Zero when cooldown is over or no world is available; otherwise the non-negative time remaining on the cooldown timer.

### `IsActive`

```cpp
bool IsActive() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Abilities")`
* **Returns:** The current active flag. For one-shot abilities this is cleared by the activation wrapper.

### `IsEnabled`

```cpp
bool IsEnabled() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Abilities")`
* **Returns:** Whether activation is currently permitted by the enabled flag.

### `IsOnCooldown`

```cpp
bool IsOnCooldown() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Abilities")`
* **Returns:** The inverse of the cooldown-complete flag.

### `SetCooldownOver`

```cpp
void SetCooldownOver();
```
* **Specifiers:** `C++ only`, protected
* **Behavior:** Marks cooldown complete; it does not broadcast an event.

### `AbilityActivated`

```cpp
virtual void AbilityActivated(AController* Controller, APawn* Pawn);
```
* **Specifiers:** `C++ only`, protected
* **Behavior:** Empty native override point called by the activation wrapper before the Blueprint hook and multicast. Override to apply the ability's gameplay behavior.

### `AbilityCancelled`

```cpp
virtual void AbilityCancelled(AController* Controller, APawn* Pawn);
```
* **Specifiers:** `C++ only`, protected
* **Behavior:** Empty native override point called during successful deactivation before the deactivation multicast.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnAbilityActivated` | `FAbilityActivationDelegate(ULimenActiveAbility* Ability)` | Broadcast on every machine that executes `Multicast_AbilityActivated`; the server reaches it after native activation and `BP_OnAbilityActivated`, while clients receive the reliable multicast. |
 `OnAbilityDeactivated` | `FAbilityActivationDelegate(ULimenActiveAbility* Ability)` | Broadcast when the reliable deactivation multicast executes after a successful authoritative deactivation. |

`FAbilityActivationDelegate` is a dynamic multicast delegate with one `ULimenActiveAbility*` parameter. Both delegate properties are `BlueprintAssignable` in the `Ability Events` category.

## Lifecycle & Usage Notes

Initialize the instance through its component before requesting activation. A request accepted by `CanActivateAbility` changes `IsActive()` immediately, even when the configured activation effect is delayed; deactivation cancels that pending delay. One-shot mode calls `AbilityActivated`, the base Blueprint hook, and the activation multicast but clears active state and starts cooldown before the native hook. Cooldown completion is timer-driven in the ability's world.

`bIsActive` is replicated independently of the multicast notifications, so clients receive the active state through property replication; the multicast implementations themselves only broadcast the delegates. Cooldown and enabled flags are local, non-replicated state. The Blueprint hook in the base is cosmetic, so it is not a substitute for authoritative gameplay logic. The class defines no server RPC for forwarding player input; call activation on authority.

`Enable()` only sets the enabled flag. If `Disable()` forcefully deactivates an active ability, the base forced-deactivation flag remains set until the next initialization; enabling it does not clear that flag.

<!-- BUG: Disable() can set ShouldForcefullyDeactivate(), but Enable() does not clear that flag; it is reset only by initialization/deinitialization. -->

## Related
* [Abilities System](limen-ability-system-system-abilities.md)
* [Quick Start: Abilities](limen-ability-system-quickstart-abilities.md)
* [ULimenAbilityBase](limen-ability-system-api-ulimen-ability-base.md)
* [ULimenVariableMovementAbility](limen-ability-system-api-ulimen-variable-movement-ability.md)