# Battery

| |
:--- | :--- |
**Module** | `LimenTools` |
**Entry Point** | `ALimenBattery` |
**Dependencies** | Public: `Core`, `CoreUObject`, `Engine`, `LimenInteraction`, `LimenAbilitySystem` |

## Overview & Problem Solved

`ALimenBattery` is an inventory item that carries its own charge. Because the charge lives on the item, each battery keeps its own level as it moves between the world and an inventory, and that level is written to SaveGame archives.

The system stores, drains, and persists charge. It does not decide who consumes it: no tool in this module reads a battery.

## Architecture & Key Components

Type | Role |
:--- | :--- |
`ALimenBattery` | `ALimenItemBase` subclass that creates and owns one capacity attribute. |
`ULimenBatteryAttribute` | Capacity meter: maximum `100`, initial value `100`, recharge rate `-1` (no automatic recharge). |
[`ULimenAttributeBase`](limen-ability-system-api-ulimen-attribute-base.md) | Base class from `LimenAbilitySystem`. Provides clamping, recharge, and change delegates. |

### `ALimenBattery` functions

Function | Behavior |
:--- | :--- |
`bool IsEmpty() const` | Returns the attribute's `IsEmpty()`. |
`float GetPercentage() const` | Returns the charge from `0` to `100`. Returns `0` if the attribute is missing. |
`void Drain(const float Value)` | Subtracts `FMath::Abs(Value)` in attribute units. A negative argument also drains. The result is clamped at `0`. |
`ULimenBatteryAttribute* GetBatteryCapacity() const` | Returns the attribute. |
`bool ShouldLoadData() const` | Returns the parent's result unchanged. |
`bool ShouldSaveData() const` | Returns the parent's result unchanged. |
`void Serialize(FArchive& Ar)` | Carries the current charge through SaveGame archives. |

None of these functions is exposed to Blueprint by this class. `Drain` uses absolute units; they equal percentage points only while the maximum is `100`.

`Capacity` itself is not marked `SaveGame`. The charge travels in the private `SaveGame` float `SavedCharge`, which is `-1` when nothing is in transit.

<!-- TODO: verify the rules behind ALimenItemBase::ShouldLoadData and ShouldSaveData; they are defined outside this module -->

## Lifecycle & Data Flow

1. **Initialization:** The constructor disables actor ticking, creates the attribute as the default subobject `BatteryAttribute`, and sets `SavedCharge` to `-1`. `OnConstruction()` calls the attribute's no-argument `Initialize()`, which sets the charge to the initial value, and then applies a pending saved charge. `BeginPlay()` only calls the parent.
2. **Runtime execution:** `Drain()` calls `ModifyValueBy` with a negative amount. The attribute broadcasts `OnAttributeChanged` on each real change, then `OnAttributeEmpty` when the charge reaches `0`. Draining an empty battery broadcasts nothing.
3. **Recharge (opt-in):** Call `GetBatteryCapacity()->SetRechargeRate()` with a positive value. The attribute then ticks on the authority and clamps at the maximum.
4. **Teardown:** The battery adds no cleanup. The attribute is collected with its actor.

### Save and restore

`Serialize()` only acts on SaveGame archives; any other archive goes straight to the parent.

* **Saving:** `SavedCharge` takes the current value, the parent writes it, and it returns to `-1`. Because `0` differs from the `-1` default, an empty battery is stored too.
* **Loading:** `SavedCharge` starts at `-1` and the parent reads the record. A value of `0` or more is applied with `SetCurrentValueAs()`.
* **Loading before initialization:** If the actor is not yet initialized (for example between `SpawnActorDeferred` and `FinishSpawning`), `SavedCharge` is kept, so `OnConstruction()` can reapply it after `Initialize()`.
* **Record without a charge:** The value stays `-1` and the battery keeps the charge it already has.

The charge is stored in attribute units, not as a percentage. The maximum is not saved.

The battery initializes the attribute without an owner actor, so the attribute's `GetOwner()` and `GetOwnerAbilityComponent()` return `nullptr`. Without an owner, the attribute has authority only in a game world that has an authority game mode.

`OnConstruction` runs again whenever construction is rerun, which resets the charge.

<!-- TODO: verify that level-placed batteries are fully initialized in cooked builds, where OnConstruction may not run on load; this matters for recharge -->

## Decoupling & Extension Points

* **Capacity:** `Capacity` is private and not editable in the Details panel. Change it from a subclass constructor with `GetBatteryCapacity()->SetInitialValue()` and `SetMaxValue()`. Changing only the maximum leaves the initial value at `100`.
* **Charge events:** Bind the attribute's native `OnAttributeChanged` and `OnAttributeEmpty` delegates. Each passes the attribute and the new value.
* **Subclass state:** Additional `SaveGame` properties on a subclass are saved through the same `Serialize()` call chain.
* **Consumers:** Any code holding a battery can call `Drain()` and `IsEmpty()`, for example a tool's `CanActivate()` and `Tick()`.
* **Internal tool charge:** `ULimenBatteryAttribute` is an attribute class, so it can also be listed in an ability component's `AttributeClasses`, such as a tool's. That is separate from `ALimenBattery`.

`FBatteryChanged` is declared in `Actors/LimenTool.h` with a `const double BatteryPercentage` parameter, but no class exposes a delegate of that type. Use the attribute delegates.

## Limitations & Edge Cases

* **Only the current charge is saved.** A changed maximum or recharge rate is not part of the record; set it again on the restored battery.
* **Charge is not replicated by the battery.** It does not register the attribute as a replicated subobject.
* **No scene root.** The battery creates no scene component. Add a mesh or interaction component in a subclass to place it in the world.
* **`IsEmpty()`** dereferences the attribute without the null check that `GetPercentage()` has.
* **A maximum of `0`** makes the percentage calculation divide by zero.
* **Attribute limitations** such as freezing also apply; see [`ULimenAttributeBase`](limen-ability-system-api-ulimen-attribute-base.md).

<!-- TODO: verify the ULimenAttributeBase behavior described on this page (delegates, authority rules, recharge ticking, and capacity setters); its source is in LimenAbilitySystem, outside this module -->

## Related

* [Quick Start: Battery](limen-tools-quickstart-battery.md)
* [Attributes System](limen-ability-system-system-attributes.md)
* [Module Overview](limen-tools-overview.md)
