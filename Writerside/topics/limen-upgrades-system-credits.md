# Credits

 | |
 :--- | :--- |
 **Module** | `LimenUpgrades` |
 **Entry Point** | `ULimenCreditsComponent` |
 **Dependencies** | `Core`, `CoreUObject`, `Engine`, `NetCore` (push-model replication) |

## Overview & Problem Solved

The Credits system is a per-actor wallet. It holds one replicated balance, applies an optional multiplier to income, rejects overdrafts by default, and notifies listeners when the balance changes.

It exists as its own component so that spenders only need a `ULimenCreditsComponent*`. [Upgrades](limen-upgrades-system-upgrades.md) and the [Upgrade Shop](limen-upgrades-system-upgrade-shop.md) both receive the wallet as a parameter and never look it up themselves. You decide where it lives: typically on a `PlayerState` for a personal balance, or a `GameState` for a shared one.

It handles a single currency and keeps no transaction history. Nothing in the module persists the balance.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenCreditsComponent`](limen-upgrades-api-ulimen-credits-component.md) | Owns the balance, the deposit multiplier, and the overdraft rule. |
 `FCreditsUpdate` | Delegate type of `OnCreditsUpdated`: `(ULimenCreditsComponent* CreditsComponent, const FString NewCreditsString)`. |

### State

 Member | Type | Default | Replicated | Purpose |
 :--- | :--- | :--- | :--- | :--- |
 `CurrentCredits` | `int64` (private, `Transient`) | `0` | Yes (push model) | The balance. |
 `StartingCredits` | `uint64` (`EditDefaultsOnly`) | `0` | No | Copied into the balance at `BeginPlay`. |
 `bAllowNegativeBalance` | `bool` (`EditDefaultsOnly`, `BlueprintReadOnly`) | `false` | No | Lets `WithdrawCredits` overdraw. |
 `Multiplier` | `float` (private) | `1.0` | No | Scales later deposits. Never negative. |

### Operations

 Function | Blueprint | Authority check | Behavior |
 :--- | :--- | :--- | :--- |
 `DepositCredits(int64)` | Callable | Yes | Adds `floor(Multiplier * NewCredits)` and notifies. Does nothing if that result is `0` or less. |
 `WithdrawCredits(int64)` | Callable | Yes | Subtracts the amount and notifies, or returns `false`. |
 `GetCreditsString()` | Callable | No | Balance formatted with `%lld` (signed, no separators). |
 `GetCredits()` | C++ only | No | Balance as `int64`. |
 `SetStartingCredits(int32)` | C++ only | Yes | Changes the value `BeginPlay` will apply. Negative input becomes `0`. |
 `SetCreditsMultiplier(float)` | C++ only | Yes | Changes the deposit multiplier. Negative input becomes `0`. Does not notify. |

## Lifecycle & Data Flow

1. **Construction:** Replication is enabled by default. The balance and starting amount are `0`, overdrafts are disabled, and the multiplier is `1`.
2. **Initialization (`BeginPlay`):** If the owner has authority, `CurrentCredits = StartingCredits` and the property is marked dirty. Clients leave the balance alone, so a value that replicated early is kept. `BeginPlay` does **not** broadcast `OnCreditsUpdated`, so server listeners must read the initial value themselves. It also discards any deposit made before `BeginPlay`.
3. **Deposit (server):** The product `Multiplier * NewCredits` is computed in `double` and floored to `int64`. A result of `0` or less returns early, with no change and no notification. Otherwise it is added to the balance, the property is marked dirty, and `CreditsUpdated()` is called.
4. **Withdrawal (server):** A negative amount returns `false`. If overdrafts are disabled and the balance is lower than the amount, it returns `false`. Otherwise the balance is reduced, marked dirty, and `CreditsUpdated()` is called. A withdrawal of `0` succeeds and notifies.
5. **Replication (clients):** When a new balance arrives, `OnRep_CurrentCredits` calls `CreditsUpdated()`.
6. **Teardown:** There is no `EndPlay` logic. The component holds no handles, timers, or object references.

`CreditsUpdated()` broadcasts `OnCreditsUpdated(this, GetCreditsString())`. The server calls it directly from `DepositCredits` and `WithdrawCredits`, and clients reach it through the rep notify.

## Decoupling & Extension Points

- **`OnCreditsUpdated`** (`BlueprintAssignable`): the intended hook for UI and other observers.
- **`virtual void CreditsUpdated()`** (protected): override in a C++ subclass to react to changes. Call `Super::CreditsUpdated()` to keep the delegate firing.
- **`bAllowNegativeBalance` / `StartingCredits`**: configure in a Blueprint subclass or on the component's class defaults.

The mutating functions are not virtual.

## Limitations & Edge Cases

- **Deposits cannot remove credits.** Negative amounts are ignored silently. Use `WithdrawCredits` to take credits away.
- **No overflow protection.** Deposits and overdrafts are not checked against the `int64` range. `StartingCredits` is a `uint64` cast to `int64`, so a class default above the `int64` maximum becomes negative.
- **Flooring and float precision.** The multiplier is a `float`. For example, `0.7f` is slightly below `0.7`, so depositing `10` adds `6`, not `7`.
- **Authority.** `check()` asserts when a client calls a mutating function or setter, including from Blueprint. In builds without checks the call changes the client's local value instead.
- **Overdrafts and other systems.** `CanRerollShop` and `CanApplyUpgrade` always require a sufficient balance, so `bAllowNegativeBalance` only affects direct `WithdrawCredits` calls.
- **Server-only settings.** The multiplier is not replicated.

## Related

* [Quick Start: Credits](limen-upgrades-quickstart-credits.md)
* [Module Overview](limen-upgrades-overview.md)
