# ULimenCreditsComponent

 | |
 :--- | :--- |
 **Module** | `LimenUpgrades` |
 **Header** | `#include "Components/LimenCreditsComponent.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenCreditsComponent` owns an actor's replicated signed 64-bit credit balance. It provides authority-checked deposit and withdrawal operations and a formatted string for UI or other listeners. The component does not implement a client-to-server request RPC; callers must route transactions to the owning server themselves.

The live balance is stored as an `int64` and replicated from the owning actor. A positive deposit or successful withdrawal broadcasts `OnCreditsUpdated` locally; receiving a changed replicated balance also broadcasts it on the client. The component initializes the live balance from `StartingCredits` at `BeginPlay`, on authority only.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnCreditsUpdated` | `FCreditsUpdate` | Empty delegate | `BlueprintAssignable` | Dynamic multicast event carrying this component and the new balance formatted by `GetCreditsString()`. |
 `bAllowNegativeBalance` | `bool` | `false` | `EditDefaultsOnly, BlueprintReadOnly`, `Category="Credits"` | When false, withdrawals larger than the current balance fail. When true, a valid nonnegative withdrawal can reduce the signed balance below zero. |
 `StartingCredits` | `uint64` | `0` | `EditDefaultsOnly`, `Category="Credits"` | Amount converted to `int64` and assigned to `CurrentCredits` during authority-side `BeginPlay`. Values above `MAX_int64` cannot be represented by the live balance. Changing it after play begins does not immediately change that balance. |
 `Multiplier` | `float` | `1.0f` | Private, non-reflected | Non-replicated multiplier applied to deposits. `SetCreditsMultiplier()` clamps assigned values to zero or above. |
 `CurrentCredits` | `int64` | `0` | Private, `ReplicatedUsing=OnRep_CurrentCredits, Transient` | Live replicated balance. Authority-side initialization, positive deposits, and successful withdrawals mark it dirty for push-model replication. |

## Functions

### `ULimenCreditsComponent`
```cpp
explicit ULimenCreditsComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** `ObjectInitializer` — Unreal object initializer; defaults to `FObjectInitializer::Get()`.
* **Returns:** A new component.
* **Behavior:** Enables component replication by default and initializes the starting and current balances to zero, negative balances to disabled, and the deposit multiplier to `1.0f`.

### `GetLifetimeReplicatedProps`
```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** C++ override.
* **Parameters:** `OutLifetimeProps` — Unreal's replication-property list.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass implementation and registers `CurrentCredits` for unconditional replication with `REPNOTIFY_OnChanged` and push-model replication enabled.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls `Super::BeginPlay()`. If the owner exists and has authority, it converts `StartingCredits` to `int64`, assigns `CurrentCredits`, and marks the replicated property dirty. It does not call `CreditsUpdated()` directly.

<!-- BUG: StartingCredits is uint64 but CurrentCredits is int64; BeginPlay does not clamp values above MAX_int64 before conversion. -->

### `DepositCredits`
```cpp
void DepositCredits(const int64 NewCredits);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Credits")`
* **Parameters:** `NewCredits` — signed amount multiplied by the component's current deposit multiplier.
* **Returns:** Nothing.
* **Behavior:** Checks that the owning actor exists and has authority. It floors `Multiplier * NewCredits` to `int64`; if the result is zero or negative, it returns without mutation or broadcast. Otherwise it adds the amount to `CurrentCredits`, marks the balance dirty, and broadcasts `OnCreditsUpdated`. Addition is not saturated on overflow.

### `WithdrawCredits`
```cpp
bool WithdrawCredits(const int64 OutCredits);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Credits")`
* **Parameters:** `OutCredits` — requested withdrawal; negative values are rejected.
* **Returns:** `true` after a successful withdrawal; `false` for a negative request or an insufficient balance when negative balances are disabled.
* **Behavior:** Checks that the owner exists and has authority. When negative balances are disabled, it checks affordability before subtracting. A successful subtraction marks the balance dirty and broadcasts `OnCreditsUpdated`. When negative balances are allowed, an amount larger than the balance can make the signed balance negative.

### `GetCreditsString`
```cpp
FString GetCreditsString() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Credits")`
* **Parameters:** None.
* **Returns:** The current signed balance formatted as a decimal string using `%lld`.
* **Behavior:** Formats `CurrentCredits`; it does not mutate state or broadcast an event.

### `GetCredits`
```cpp
int64 GetCredits() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The current `int64` balance.
* **Behavior:** Returns `CurrentCredits` without formatting or changing it.

### `SetStartingCredits`
```cpp
void SetStartingCredits(const int32 NewStartingCredits);
```
* **Specifiers:** C++ only.
* **Parameters:** `NewStartingCredits` — value saved for initialization at `BeginPlay`; the parameter is signed even though the stored property is unsigned.
* **Returns:** Nothing.
* **Behavior:** Checks owner authority and assigns `max(NewStartingCredits, 0)` to `StartingCredits`. It only changes the amount used by `BeginPlay`; it does not change `CurrentCredits` after initialization.

### `SetCreditsMultiplier`
```cpp
void SetCreditsMultiplier(const float NewMultiplier);
```
* **Specifiers:** C++ only.
* **Parameters:** `NewMultiplier` — factor used for subsequent deposits; negative values are clamped to zero.
* **Returns:** Nothing.
* **Behavior:** Checks owner authority and replaces the local deposit multiplier with `max(NewMultiplier, 0.0f)`. Existing balance is unchanged; the multiplier is not replicated.

### `CreditsUpdated`
```cpp
virtual void CreditsUpdated();
```
* **Specifiers:** Protected C++ virtual method.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Broadcasts `OnCreditsUpdated` with `this` and the current formatted balance. Deposits, successful withdrawals, and `OnRep_CurrentCredits()` call it.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnCreditsUpdated` (`FCreditsUpdate`) | `FCreditsUpdate(ULimenCreditsComponent* CreditsComponent, const FString NewCreditsString)` | After a deposit whose floored amount is positive, every successful withdrawal (including a zero withdrawal), and when `OnRep_CurrentCredits()` receives a changed replicated balance. It is not explicitly fired by `BeginPlay` or failed operations. |

## Lifecycle & Usage Notes

- Add the component to the actor whose balance it represents. The actor must replicate for clients to receive `CurrentCredits`.
- Mutating calls use `check(GetOwner() && GetOwner()->HasAuthority())`; they are not RPCs. In configurations where checks are compiled out, the assertion is not a security or network-validation boundary.
- `OnRep_CurrentCredits()` calls `CreditsUpdated()` after the client receives a changed value. The event is therefore delivered on the server for local mutations and on clients for replicated changes.
- `SetStartingCredits()` only changes the value used by `BeginPlay`; use a deposit or withdrawal to change the live balance after initialization.
- Negative withdrawals and deposits are rejected (a deposit whose floored result is zero also has no effect). `SetStartingCredits()` clamps negative values to zero, and `SetCreditsMultiplier()` clamps negative multipliers to zero.

## Related
* [Credits System](limen-upgrades-system-credits.md)
* [Credits Quick Start](limen-upgrades-quickstart-credits.md)
* [Module Overview](limen-upgrades-overview.md)