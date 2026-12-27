# ULimenVariableMovementAbility

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "Abilities/LimenVariableMovementAbility.h"` |
 **Inherits** | `ULimenActiveAbility` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenVariableMovementAbility` is the module's sprint-style active ability. When activated it requests sprint mode, adjusts the owning character movement component's upright and crouched speeds, and drains a `ULimenStaminaAttribute` while active. It only activates when the character is moving, movement component exists, the base active-ability checks pass, and an available stamina attribute is not empty.

The ability does not create its own stamina attribute or movement component. It finds the movement component directly from the owner and stamina through the owner's ability component during initialization. The movement component is required for activation; stamina is optional in the implementation, so sprint can proceed without a stamina lookup result.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `CharacterMovementComponent` | `TWeakObjectPtr<UCharacterMovementComponent>` | Unset until initialization | Protected C++ member | Movement component whose walk speed values are changed. |
 `bIsSprinting` | `bool` | `false` | Protected C++ member | Tracks whether sprint speeds are currently applied. |
 `SprintSpeed` | `float` | `800.f` | `EditDefaultsOnly, Category="Limen"` | Upright maximum speed while sprinting. |
 `CrouchSprintSpeed` | `float` | `300.f` | `EditDefaultsOnly, Category="Limen"` | Crouched maximum speed while sprinting. |
 `WalkSpeed` | `float` | `400.f` | `EditDefaultsOnly, Category="Limen"` | Upright normal maximum speed. |
 `CrouchWalkSpeed` | `float` | `200.f` | `EditDefaultsOnly, Category="Limen"` | Crouched normal maximum speed. |
 `SprintStaminaDrainRate` | `float` | `13.f` | `EditDefaultsOnly, Category="Limen"` | Stamina units consumed per second while sprinting; each tick multiplies this rate by `DeltaTime`. |

The stamina pointer and sprint-request flag are private implementation state and are not reflected properties.

## Functions

### `ULimenVariableMovementAbility`

```cpp
ULimenVariableMovementAbility();
```
* **Specifiers:** `C++ only`
* **Behavior:** Sets cooldown to zero, movement-speed defaults to 800/300/400/200, stamina drain to 13, and sprint request/state to false.

### `Initialize`

```cpp
virtual void Initialize(AActor* InOwner) override;
```
* **Specifiers:** `C++ only`
* **Parameters:** `InOwner` is forwarded to the active-ability base.
* **Behavior:** Initializes the base, obtains the owner's `UCharacterMovementComponent`, and, if found, sets walking mode and normal upright/crouched speeds. It then gets the owner's ability component and looks up `ULimenStaminaAttribute` when the component exists. Missing movement or ability components are handled without dereferencing null; a missing movement component prevents activation, while missing stamina does not by itself prevent activation.

### `Tick`

```cpp
virtual void Tick(float DeltaTime) override;
```
* **Specifiers:** `C++ only`
* **Parameters:** `DeltaTime` is elapsed frame time and scales the stamina drain.
* **Behavior:** Calls base tick; while active and a stamina object exists, subtracts `SprintStaminaDrainRate * DeltaTime`. If stamina is empty, it requests deactivation, restores walk mode when the movement component is valid, and returns. Otherwise it restores walk mode when sprint is no longer requested or applies sprint mode when requested but not already active.

### `CanActivateAbility`

```cpp
virtual bool CanActivateAbility() const override;
```
* **Specifiers:** `C++ only`
* **Returns:** False if the active-ability base rejects activation, the movement component is missing, an available stamina attribute is empty, or last-update velocity is nearly zero. If no stamina attribute was found, the stamina-empty check is skipped.

### `AbilityActivated`

```cpp
virtual void AbilityActivated(AController* Controller, APawn* Pawn) override;
```
* **Specifiers:** `C++ only`, protected
* **Behavior:** Calls the base hook and sets the sprint-request flag. The tick applies sprint movement mode.

### `AbilityCancelled`

```cpp
virtual void AbilityCancelled(AController* Controller, APawn* Pawn) override;
```
* **Specifiers:** `C++ only`, protected
* **Behavior:** Calls the base hook and clears the sprint-request flag. The next tick restores walk mode.

### `SetSprintMode`

```cpp
void SetSprintMode();
```
* **Specifiers:** `C++ only`, private
* **Behavior:** Marks the ability as sprinting and assigns upright and crouched sprint speeds to the movement component.

### `SetWalkMode`

```cpp
void SetWalkMode();
```
* **Specifiers:** `C++ only`, private
* **Behavior:** Clears the sprinting flag and restores configured upright and crouched walking speeds.

## Lifecycle & Usage Notes

Configure the owner with a `UCharacterMovementComponent`, add a stamina attribute to its `ULimenAbilityComponent`, and initialize the ability through that component before activation. Activation requires non-negligible movement velocity. Stamina consumption is scaled by elapsed tick time; when stamina reaches empty, the ability requests deactivation and restores walk speeds. Without a stamina attribute, activation may still proceed and no stamina is drained. Repeated initialization resets movement to walk speeds.

## Related
* [Abilities System](limen-ability-system-system-abilities.md)
* [Quick Start: Abilities](limen-ability-system-quickstart-abilities.md)
* [ULimenActiveAbility](limen-ability-system-api-ulimen-active-ability.md)
* [ULimenStaminaAttribute](limen-ability-system-api-ulimen-stamina-attribute.md)