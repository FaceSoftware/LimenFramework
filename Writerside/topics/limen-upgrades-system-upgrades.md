# Upgrades

 | |
 :--- | :--- |
 **Module** | `LimenUpgrades` |
 **Entry Point** | `ULimenUpgrade` |
 **Dependencies** | `Core`, `CoreUObject`, `Engine` (`UCurveFloat`, `UNetDriver`), `NetCore` (push-model replication) |

## Overview & Problem Solved

A `ULimenUpgrade` is one purchasable, levelled improvement. It knows its name and description, what each level costs, what value each level grants, and its current level. A purchase charges a [Credits](limen-upgrades-system-credits.md) wallet, runs your effect on server and clients, and raises the level.

Designers tune cost and value with float curves. Programmers implement the effect by overriding one C++ function. The class is a plain `UObject` rather than a component, so an actor can hold any number of them, and the [Upgrade Shop](limen-upgrades-system-upgrade-shop.md) can offer them as classes without creating instances.

<warning>
<p>The class is marked <b>work in progress</b> in its header: it may be broken or only partially implemented.</p>
</warning>

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenUpgrade`](limen-upgrades-api-ulimen-upgrade.md) | Upgrade definition (class defaults) plus runtime state (instance). `Blueprintable`. |
 `FUpgradeApplied` | Delegate type of `OnUpgradeApplied`: `(ULimenUpgrade* Upgrade)`. |
 [`ULimenCreditsComponent`](limen-upgrades-api-ulimen-credits-component.md) | Wallet passed into each purchase. Not stored by the upgrade. |
 `UCurveFloat` | `CostFunction` and `UpgradeFunction`, sampled at the level number. |

### Configuration

 Property | Type | Default | Meaning |
 :--- | :--- | :--- | :--- |
 `UpgradeName` | `FText` | `DefaultUpgradeName` | Display name. |
 `UpgradeDescription` | `FText` | `DefaultUpgradeDescription` | Display description. |
 `MaxLevel` | `int32` | `0` | Highest level. `0` means no limit. |
 `CostFunction` | `TObjectPtr<UCurveFloat>` | `nullptr` | Level to cost. Required for purchase. |
 `UpgradeFunction` | `TObjectPtr<UCurveFloat>` | `nullptr` | Level to value. Required for purchase. |

All five are protected, `EditDefaultsOnly`, and `BlueprintReadOnly`. There are no public C++ getters for them.

### Runtime State

 Member | Replicated | Meaning |
 :--- | :--- | :--- |
 `CurrentLevel` | Yes, with `OnRep_CurrentLevel` | Starts at `0`. Readable through `GetCurrentUpgradeLevel()`. |
 `BoundController`, `BoundPawn` | Yes | Weak pointers to the last purchaser. Private, with no getter. |
 `UpgradeCostMultiplier`, `UpgradeValueMultiplier` | Yes | Start at `1`. |
 `LastUpgradeCostMultiplierLevel`, `LastUpgradeValueMultiplierLevel` | No | One-entry history of the previous multiplier. |

### Ownership

The module never creates upgrade instances. You create them with `NewObject`, and **the outer must be the owning actor**: RPC routing uses `Cast<AActor>(GetOuter())`. An upgrade outered to a component, a subsystem, or the transient package cannot send remote calls.

For replication, the owning actor must also register the instance with `AddReplicatedSubObject` (with `bReplicateUsingRegisteredSubObjectList` enabled), or replicate it through `ReplicateSubobjects`. Keep a `UPROPERTY` reference so it is not garbage collected.

## Lifecycle & Data Flow

### 1. Initialization

The constructor sets both multipliers to `1`, both history entries to `(INDEX_NONE, 1)`, `MaxLevel` and `CurrentLevel` to `0`, and placeholder texts. There is no explicit initialize call.

### 2. Eligibility: `CanApplyUpgrade`

Returns `false` when:

1. `MaxLevel` is not `0` and `CurrentLevel >= MaxLevel`.
2. Either curve is missing.
3. The controller, pawn, or wallet is null.
4. The wallet holds less than `GetCost(CurrentLevel + 1)`.

It does not check that the pawn belongs to the controller, or that the wallet belongs to either of them.

### 3. Purchase: `ProcessUpgrade` (server)

1. Returns immediately if `CanApplyUpgrade(...)` is `false`.
2. Computes `NextLevel = CurrentLevel + 1` and withdraws `GetCost(NextLevel)` from the wallet, returning if the withdrawal fails. A successful withdrawal fires the wallet's `OnCreditsUpdated`.
3. Stores `BoundController` and `BoundPawn`.
4. Computes `GetUpgradeValue(NextLevel)`.
5. Calls `Multicast_ProcessUpgrade` (reliable), which runs `ProcessUpgradeInternal` with that value.
6. Sets `CurrentLevel = NextLevel`.
7. Calls `CurrentLevelChanged()`, which broadcasts `OnUpgradeApplied`.

<note>
<p>Step 5 happens before step 6, so <code>GetCurrentUpgradeLevel()</code> inside <code>ProcessUpgradeInternal</code> still returns the old level on the server. Use the value passed in.</p>
</note>

The function returns `void` and does not log a rejected purchase. To detect success, compare `GetCurrentUpgradeLevel()` before and after the call.

<!-- BUG: ProcessUpgrade stores the int32 cost in a float before withdrawing; above 16,777,216 the charged amount can differ from GetCost, and a rounded-up amount can reject a purchase CanApplyUpgrade allowed -->

The cost passes through a `float` on its way to the wallet. Above 16,777,216 the amount charged can differ from `GetCost`. If it rounds up past the balance, the purchase does nothing although `CanApplyUpgrade` returned `true`.

### 4. Cost and Value Evaluation

```text
GetCost(Level)         = int32( CostFunction(Level)    * multiplier )
GetUpgradeValue(Level) =        UpgradeFunction(Level) * multiplier
```

The cost is truncated to an integer. The multiplier is the current one, **except** when `Level` matches the level stored in the history entry, in which case the previous multiplier is used.

`SetCostMultiplier` and `SetValueMultiplier` each store `(CurrentLevel, old multiplier)` and then apply the new multiplier. This keeps the figures for the level you were on when the multiplier changed. Only one entry is kept per multiplier, so a second call replaces "old" with the value from the first call.

The history starts at level `INDEX_NONE`, so until a setter is called every real level uses the current multiplier. The history is not replicated: after a multiplier change, a client evaluates the level it was on with the new multiplier, while the server still uses the old one.

### 5. Networking

`IsSupportedForNetworking` returns `true`. `GetFunctionCallspace` and `CallRemoteFunction` are overridden to treat the outer actor as the owner and send through its `UNetDriver`:

 RPC kind | On server | On client |
 :--- | :--- | :--- |
 Static or non-net function | Local | Local |
 `NetMulticast` | Local and remote | Local |
 `Client` | Remote | Local |
 `Server` | Local | Remote |

With no outer actor or net driver (for example in standalone), the multicast runs locally, so purchases still work.

On clients, the multicast runs `ProcessUpgradeInternal`, and `OnRep_CurrentLevel` calls `CurrentLevelChanged()`.

### 6. Teardown

The upgrade has no teardown logic. If you registered it as a replicated subobject, remove it with `RemoveReplicatedSubObject` before discarding it. Reverting applied effects is your responsibility.

## Decoupling & Extension Points

 Hook | Kind | Use |
 :--- | :--- | :--- |
 `ProcessUpgradeInternal(Controller, Pawn, Value)` | Protected C++ `virtual`, empty by default | Apply the effect. |
 `CurrentLevelChanged()` | Protected C++ `virtual` | React to level changes. Call `Super` to keep `OnUpgradeApplied`. |
 `CanApplyUpgrade` | `virtual`, `BlueprintCallable` | Add prerequisites in C++. Call `Super`. |
 `GetCost`, `GetUpgradeValue` | `virtual`, `BlueprintCallable` | Replace the curve formula. |
 `SetCostMultiplier`, `SetValueMultiplier` | `virtual`, `BlueprintCallable` | Discounts and buffs. |
 `OnUpgradeApplied` | `BlueprintAssignable` delegate | Observe level changes. |

<note>
<p><code>ProcessUpgradeInternal</code> and <code>CanApplyUpgrade</code> are not Blueprint events. A pure Blueprint subclass can configure curves and texts and bind <code>OnUpgradeApplied</code>, but cannot override the effect or the rules.</p>
</note>

`CanApplyUpgrade` still requires both curves in the base implementation, even if you override the cost and value functions.

## Limitations & Edge Cases

- **Rejected purchases are silent.** `ProcessUpgrade` returns without any result or delegate. Use `CanApplyUpgrade` to drive UI.
- **No authority guard of its own.** `ProcessUpgrade` is `BlueprintCallable`. On a client, a purchase that passes `CanApplyUpgrade` reaches the wallet's authority `check()` and asserts.
- **Negative costs do nothing.** A negative cost can pass `CanApplyUpgrade`, but `WithdrawCredits` rejects it, so the level does not change. The multiplier setters do not validate their input.
- **Missing curves crash direct queries.** `GetCost` and `GetUpgradeValue` dereference the curve without a null check.
- **Late joiners do not replay effects.** They receive `CurrentLevel` but not earlier multicasts, so replicate any lasting gameplay state through your own properties.
- **Server-only multipliers.** The setters have no authority check; a client-side call changes only that client's copy until the server replicates a new value.
- **No persistence.** Levels are not saved, and there is no public function to restore a level.

## Related

* [Quick Start: Upgrades](limen-upgrades-quickstart-upgrades.md)
* [Module Overview](limen-upgrades-overview.md)
