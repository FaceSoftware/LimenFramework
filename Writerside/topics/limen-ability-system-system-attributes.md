# Attributes

| | |
| :--- | :--- |
| **Module** | `LimenAbilitySystem` |
| **Entry Point** | `ULimenAttributeBase`, created by `ULimenAbilityComponent` |
| **Dependencies** | `Core`, `CoreUObject`, `Engine`, `NetCore`, `LimenStorage`, `LimenCore` |

## Overview & Problem Solved

An attribute is a meter with a value between `0` and a maximum, such as health, stamina, or a shield. `ULimenAttributeBase` handles clamping, timed recharge, optional freezing, replication, and notifications, so gameplay code only reads it, changes it, and listens.

It is a value container, not a modifier stack: there are no temporary effects, modifiers, or formulas.

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ULimenAttributeBase`](limen-ability-system-api-ulimen-attribute-base.md) | Concrete base class. A `ULimenStorageItem` and `FTickableGameObject`. You can use it directly or subclass it. |
| [`ULimenHealthAttribute`](limen-ability-system-api-ulimen-health-attribute.md) | Maximum 100, initial 100, no recharge. It assigns no `DevelopmentName`. |
| [`ULimenStaminaAttribute`](limen-ability-system-api-ulimen-stamina-attribute.md) | Maximum 100, initial 100, recharge 5 per second. `DevelopmentName` `att_stamina`, display name `Stamina`, category `Player`. |
| `FAttributeUpdate` | Native multicast delegate type, `void(ULimenAttributeBase*, const float NewValue)`. |

### Configuration

All of these are `protected` and `EditAnywhere`, with public accessors.

| Property | Default | Meaning |
| :--- | :--- | :--- |
| `MaxValue` | `100` | Upper bound. Replicated. The lower bound `MinValue` is the constant `0`. |
| `InitialValue` | `100` | Value assigned by `Initialize`. |
| `RechargeRate` | `0` | Units per second. Zero or negative disables recharge, so it cannot be used to drain. Replicated. |
| `RechargeDelay` | `0` to `0` | Range in seconds. A random delay from it pauses recharge after a change. |
| `bShouldFreezeWhenValueIsReached` | `false` | Freeze when the value enters `FreezeRange`. |
| `FreezeRange` | Default-constructed `FFloatRange` | Set it explicitly when you enable freezing. |
| `bLogValue` | `false` | Editor builds only: logs the value every tick. |

`CurrentValue` itself is private, replicated with `OnRep_CurrentValue`, and marked `SaveGame`.

<!-- TODO: verify the default bounds of FFloatRange; an unbounded default would freeze an attribute on its first in-range change -->

### Delegates

On the server (and in standalone):

| Delegate | When it fires |
| :--- | :--- |
| `OnAttributeChanged` | The value changes through `SetCurrentValueAs`, which covers results **strictly between** the bounds, `Initialize`, and direct calls. |
| `OnAttributeFull` | The value is moved to the maximum by `Full()`, a clamped set or modify, recharge, or a lowered maximum. |
| `OnAttributeEmpty` | The value is moved to zero by `Empty()` or a clamped set or modify. |

`OnAttributeChanged` does **not** fire when a change lands on a bound, although the header comment says it does. A health bar must listen to all three delegates.

<!-- BUG: SetCurrentValueAsMax and SetCurrentValueAsMin do not call AttributeUpdated or broadcast OnAttributeChanged -->

They are not dynamic delegates, so Blueprints cannot bind to them. The protected virtual hooks `AttributeUpdated`, `AttributeFull`, and `AttributeEmpty` are called just before the matching broadcast.

## Lifecycle & Data Flow

### 1. Initialization

* `Initialize(Owner)` stores a weak owner pointer, finds the owner's ability component, and calls `Initialize()`.
* `Initialize()` lifts the freeze left by `Deinitialize`, assigns `InitialValue`, enables conditional ticking, and marks the attribute initialized. You can call it alone for an attribute that has no owner actor.
* The assignment goes through `SetCurrentValueAs`. It does not clamp `InitialValue`, does not fire `OnAttributeFull`, can fire `OnAttributeChanged`, and applies the freeze-range rule.
* If the attribute was frozen with `FreezeAttribute` or by its freeze range, the freeze persists and `InitialValue` is not applied.
* A value loaded into the `SaveGame` property is overwritten if `Initialize` runs afterwards on an attribute that is not frozen.

### 2. Changing the value

| Function | Behavior |
| :--- | :--- |
| `SetValue(V)` | At or above the maximum, or at or below zero: moves to the bound and fires full or empty. Otherwise assigns. |
| `ModifyValueBy(Delta)` | Adds, with the same bound handling. `+=` and `-=` call it. |
| `SafeModifyValueBy(Delta)` | Calls `ModifyValueBy` and returns the unapplied amount as a positive magnitude. |
| `ModifyValuePercentageBy(P)` | Adds `CurrentValue * P`, with the same bound handling. `0.1` means +10%. It cannot raise an empty attribute. |
| `Full()`, `Empty()`, `SetCurrentValueAsMax()`, `SetCurrentValueAsMin()` | Go to a bound and fire the matching notification. The last two are C++ only. |
| `SetCurrentValueAs(V)` | C++ only. Assigns without clamping and fires only `OnAttributeChanged`. |
| `SetMaxValue(M)` | Replaces the maximum, never below zero, then re-applies the current value so it is clamped. |
| `ModifyMaxValueBy(Delta)` | The same, relative to the current maximum. |
| `ModifyMaxValuePercentageBy(P)` | Calls `ModifyMaxValueBy(MaxValue * P)`. |

All value writes are ignored while the attribute is frozen, or when the value is already there.

There are two internal paths, and they do different things:

| Step | In-range change (`SetCurrentValueAs`) | Move to a bound (`SetCurrentValueAsMax` / `Min`) |
| :--- | :--- | :--- |
| Store and mark dirty | Yes | Yes |
| Apply the freeze-range rule | Yes | **No** |
| `AttributeUpdated` (starts the recharge delay) | Yes | **No** |
| Notification | `OnAttributeChanged` | `AttributeFull` / `AttributeEmpty` and `OnAttributeFull` / `OnAttributeEmpty` |

As a result:

* A `FreezeRange` that only contains `0` or the maximum never triggers from gameplay changes. Call `FreezeAttribute(true)` from an `OnAttributeEmpty` listener instead.
* A single change that empties an attribute starts no recharge delay. Recharge resumes on the next tick, unless a delay from an earlier change is still running.
* Lowering the maximum below the current value fires only `OnAttributeFull`. Lowering it to zero also reports "full", not "empty".

<!-- BUG: Moves to a bound skip the freeze-range check and the recharge delay -->

### 3. Recharge

The attribute ticks on the authority. When `RechargeRate` is positive and the delay timer is not running, `Tick` calls the virtual `Recharge(DeltaTime)`, which adds `RechargeRate * DeltaTime`.

`AttributeUpdated` starts the delay timer after every in-range change that did not come from recharge, including increases such as healing. A range without a lower bound never starts a delay. A range without an upper bound picks a random time up to the maximum `float`. A zero-length delay, the default, does not pause recharge. No timer is set if `GetWorld()` returns `null`.

<!-- TODO: verify whether ULimenStorageItem overrides GetWorld; ULimenAttributeBase does not -->

### 4. Freezing

`IsFrozen()` is `true` if either of two independent flags is set:

* **Explicit freeze:** set by `FreezeAttribute(true)`, or by the freeze range when `bShouldFreezeWhenValueIsReached` is on and an in-range change lands inside `FreezeRange`. The notification for that change still fires. Only `FreezeAttribute(false)` clears it.
* **Deactivation freeze:** set by `Deinitialize` and cleared by `Initialize`.

`SetMaxValue` and `ModifyMaxValueBy` still change the maximum of a frozen attribute, but the current value cannot be clamped to it.

### 5. Replication

`CurrentValue`, `RechargeRate`, and `MaxValue` replicate as push-model properties, and the setters mark them dirty. On clients, `OnRep_CurrentValue` fires empty or full when the value is at a bound, **then** calls `AttributeUpdated` and fires changed. Clients therefore receive `OnAttributeChanged` at the bounds, unlike the server.

Nothing notifies clients when only the maximum or recharge rate changes. The frozen state, initial value, freeze settings, and recharge delay are not replicated.

Client attributes are never initialized: `IsInitialized()` is `false`, `GetOwner()` is `null`, `HasAuthority()` is `false`, and they do not tick. The setters do not check authority, so calling them on a client changes only the local copy.

`HasAuthority()` returns the owner's authority. Without an owner it returns `true` only in a game world that has a game mode.

### 6. Teardown

`Deinitialize(Owner)` clears the recharge delay timer, stops ticking, sets the deactivation freeze, marks the attribute uninitialized, and releases the owner and component. The current value is kept.

## Decoupling & Extension Points

* **Subclass** to set defaults in a constructor. This is essentially all the two built-in attributes do.
* **Override** `Recharge` for non-linear regeneration, or `AttributeUpdated`, `AttributeFull`, and `AttributeEmpty` for reactions inside the attribute. Call `Super::AttributeUpdated()` to keep the recharge delay. `IsBeingUpdatedByRecharge()` tells you the source of a change.
* **Override** `Initialize`, `Deinitialize`, `IsInitialized`, or the tick functions for attributes with a different owner or update policy. `OnRep_CurrentValue` is also virtual.
* **Listen** to the three delegates to drive UI and gameplay without coupling the attribute to them.
* **Queries:** `GetCurrentValue`, `GetCurrentValueAsPercentage` (0 to 100), `GetCurrentValueNormalized` (0 to 1), `GetValueUntilMax`, `IsEmpty`, `IsFull`, and `StatsMakeSense` (C++ only). The percentage and normalized getters return `0` when the maximum is zero.

## Limitations & Edge Cases

* The minimum is always `0`.
* Recharge does not run while the game is paused or in the editor.
* Overriding only `Initialize(AActor*)` in a subclass hides the no-argument `Initialize()` overload on that type, as in `ULimenStaminaAttribute`.
* Attributes route RPCs through the owner like [abilities](limen-ability-system-system-abilities.md) do, with the same standalone and listen-host problem. The module declares no attribute RPC.
* This module contains no save or load code. `SaveGame` only marks the property for a serializer that honors it.

## Related

* [Quick Start: Attributes](limen-ability-system-quickstart-attributes.md)
* [Module Overview](limen-ability-system-overview.md)
