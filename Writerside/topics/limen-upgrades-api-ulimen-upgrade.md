# ULimenUpgrade

 | |
 :--- | :--- |
 **Module** | `LimenUpgrades` |
 **Header** | `#include "Upgrades/LimenUpgrade.h"` |
 **Inherits** | `UObject` |
 **Reflection** | `UCLASS(BlueprintType, Blueprintable)` |

## Purpose & Role

`ULimenUpgrade` represents one levelled, purchasable upgrade. It reads a cost and an applied value from separate `UCurveFloat` assets, checks the next purchase against a credit component and the configured maximum level, charges the wallet, and invokes a network multicast hook so derived upgrade classes can apply their effect on the server and clients. The header explicitly marks the type as work in progress, so validate its behavior in the target project's network setup before depending on it.

The object tracks its current level, the controller and pawn used for its most recent application, and replicated cost/value multipliers. It does not create its wallet, controller, pawn, owner actor, or UI. Since it is a `UObject`, its outer actor must support and register it as a replicated subobject for replicated state and the multicast RPC to reach clients.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnUpgradeApplied` | `FUpgradeApplied` | Empty delegate | `BlueprintAssignable` | Event broadcast by `CurrentLevelChanged()` with this upgrade. |
 `UpgradeName` | `FText` | `"DefaultUpgradeName"` | `EditDefaultsOnly, BlueprintReadOnly`, `Category="Upgrade"` | Display name for the upgrade. |
 `UpgradeDescription` | `FText` | `"DefaultUpgradeDescription"` | `EditDefaultsOnly, BlueprintReadOnly`, `Category="Upgrade"` | Display description for the upgrade. |
 `MaxLevel` | `int32` | `0` | `EditDefaultsOnly, BlueprintReadOnly`, `ClampMin="0"`, `Category="Upgrade"` | Maximum purchase level. The implementation treats zero as unlimited; a nonzero value blocks purchases at or above the maximum. |
 `CostFunction` | `TObjectPtr<UCurveFloat>` | Unassigned | `EditDefaultsOnly, BlueprintReadOnly`, `Category="Upgrade"` | Curve evaluated by level to determine the purchase cost. It must be assigned before the purchase-check and cost-evaluation paths are used. |
 `UpgradeFunction` | `TObjectPtr<UCurveFloat>` | Unassigned | `EditDefaultsOnly, BlueprintReadOnly`, `Category="Upgrade"` | Curve evaluated by level to determine the value passed to the subclass effect hook. It must be assigned before applying an upgrade. |
 `CurrentLevel` | `int32` | `0` | Private, `ReplicatedUsing=OnRep_CurrentLevel, BlueprintReadOnly`, `AllowPrivateAccess=true` | Current applied level. It is marked dirty after an application; clients invoke the level-change notification when its replicated value changes. |
 `BoundController` | `TWeakObjectPtr<AController>` | Null | Private, `Replicated` | Weak reference to the controller supplied for the most recent application. Updated and marked dirty by `ProcessUpgrade()`. |
 `BoundPawn` | `TWeakObjectPtr<APawn>` | Null | Private, `Replicated` | Weak reference to the pawn supplied for the most recent application. Updated and marked dirty by `ProcessUpgrade()`. |
 `UpgradeCostMultiplier` | `float` | `1.0f` | Private, `Replicated` | Multiplier used for cost curve values except when the requested level matches the saved previous-multiplier level. |
 `LastUpgradeCostMultiplierLevel` | `TPair<int32, float>` | `(INDEX_NONE, 1.0f)` | Private, non-reflected | Stores the level and prior cost multiplier when `SetCostMultiplier()` changes the multiplier. It is local cache state and is not replicated; the previous factor is used when evaluating the saved level. |
 `UpgradeValueMultiplier` | `float` | `1.0f` | Private, `Replicated` | Multiplier used for upgrade curve values except when the requested level matches the saved previous-multiplier level. |
 `LastUpgradeValueMultiplierLevel` | `TPair<int32, float>` | `(INDEX_NONE, 1.0f)` | Private, non-reflected | Stores the level and prior value multiplier when `SetValueMultiplier()` changes the multiplier. It is local cache state and is not replicated; the previous factor is used when evaluating the saved level. |

## Functions

### `ULimenUpgrade`
```cpp
ULimenUpgrade();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** A new upgrade object.
* **Behavior:** Initializes both multipliers to `1.0f`, the name and description to their default text, and maximum/current level to zero. The curve assets remain unassigned unless configured on a subclass or instance.

### `GetLifetimeReplicatedProps`
```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** C++ override.
* **Parameters:** `OutLifetimeProps` — Unreal's replication-property list.
* **Returns:** Nothing.
* **Behavior:** Calls `UObject::GetLifetimeReplicatedProps()` and registers `CurrentLevel`, `BoundController`, `BoundPawn`, `UpgradeCostMultiplier`, and `UpgradeValueMultiplier` with unconditional, push-model replication and `REPNOTIFY_OnChanged` parameters.

### `IsSupportedForNetworking`
```cpp
virtual bool IsSupportedForNetworking() const override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** Always `true`.
* **Behavior:** Marks this `UObject` as supported for networking. The object still needs to be associated with an actor that registers it as a replicated subobject.

### `GetFunctionCallspace`
```cpp
virtual int32 GetFunctionCallspace(UFunction* Function, FFrame* Stack) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `Function` — function whose network callspace is being resolved; `Stack` — Unreal VM stack parameter (not inspected by this implementation).
* **Returns:** A `FunctionCallspace` bitmask.
* **Behavior:** Returns local callspace for static or non-network functions. For network functions it finds the outer actor's net driver, determines whether that driver is on the server, and checks the topmost function's flags: a server-called multicast runs locally and remotely, a client-called multicast runs locally, server-to-client functions are remote on the server, and client-to-server functions are remote on a client. Other cases execute locally. It does not delegate to the superclass implementation.

### `CallRemoteFunction`
```cpp
virtual bool CallRemoteFunction(UFunction* Function, void* Parameters, FOutParmRec* OutParms, FFrame* Stack) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `Function` — RPC to route; `Parameters`, `OutParms`, and `Stack` — Unreal RPC invocation data forwarded to the net driver.
* **Returns:** `false` if the function, outer, outer actor, or actor net driver is unavailable; otherwise `true` after calling `ProcessRemoteFunction()` on the outer actor's net driver.
* **Behavior:** Routes a remote invocation through the outer actor, passing this object as the subobject whose RPC is being processed. It does not call the UObject superclass implementation.

### `ProcessUpgrade`
```cpp
void ProcessUpgrade(AController* InController, APawn* InPawn, ULimenCreditsComponent* CreditsComponent);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Upgrade")`
* **Parameters:** `InController` — controller associated with this application; `InPawn` — pawn receiving the effect; `CreditsComponent` — wallet to charge.
* **Returns:** Nothing.
* **Behavior:** Returns without mutation if `CanApplyUpgrade()` is false or the wallet rejects the cost withdrawal. Otherwise it calculates the next level, withdraws that level's cost, stores the supplied controller and pawn as weak references and marks them dirty, calculates the next level's value, and invokes the reliable multicast RPC. It then advances and marks `CurrentLevel` dirty and calls `CurrentLevelChanged()` locally. The method itself has no authority check; the wallet's withdrawal does, so invoke purchase processing on the server.

### `CanApplyUpgrade`
```cpp
virtual bool CanApplyUpgrade(AController* InController, APawn* InPawn, const ULimenCreditsComponent* CreditsComponent) const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Upgrade")`; virtual C++ method.
* **Parameters:** `InController`, `InPawn`, `CreditsComponent` — objects required for the prospective purchase.
* **Returns:** `false` if a nonzero maximum level has been reached, either curve is missing, any supplied object is null, or the wallet cannot cover the next level's cost; otherwise `true`.
* **Behavior:** Tests those conditions in that order. The method is a virtual validation point for subclasses. It does not mutate the wallet or upgrade state. It calls `GetCost(CurrentLevel + 1)` only after confirming both curves and all three supplied objects are non-null.

### `GetCurrentUpgradeLevel`
```cpp
int32 GetCurrentUpgradeLevel() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Upgrade")`
* **Parameters:** None.
* **Returns:** `CurrentLevel`.
* **Behavior:** Reads the current level without mutation.

### `GetCost`
```cpp
virtual int32 GetCost(int32 Level) const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Upgrade")`; virtual C++ method.
* **Parameters:** `Level` — curve level to evaluate.
* **Returns:** The `CostFunction` float value multiplied by the selected cost multiplier, converted to `int32`.
* **Behavior:** Uses the saved previous cost multiplier when `Level` equals `LastUpgradeCostMultiplierLevel.Key`; otherwise it uses the current multiplier. It dereferences `CostFunction` without a null check, so callers must configure the curve first. Conversion from the curve's float result to `int32` discards the fractional portion.

### `SetCostMultiplier`
```cpp
virtual void SetCostMultiplier(const float NewMultiplier);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Upgrade")`; virtual C++ method.
* **Parameters:** `NewMultiplier` — factor to use for future cost evaluations; it is not range-validated.
* **Returns:** Nothing.
* **Behavior:** Saves the current multiplier paired with `GetCurrentUpgradeLevel()`, assigns `NewMultiplier` without range validation, and marks the replicated multiplier dirty. Cost evaluations at that saved level use the saved prior multiplier; other levels use the new multiplier.

### `GetUpgradeValue`
```cpp
virtual float GetUpgradeValue(int32 Level) const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Upgrade")`; virtual C++ method.
* **Parameters:** `Level` — curve level to evaluate.
* **Returns:** The `UpgradeFunction` float value multiplied by the selected value multiplier.
* **Behavior:** Uses the saved previous value multiplier when `Level` equals `LastUpgradeValueMultiplierLevel.Key`; otherwise it uses the current multiplier. It dereferences `UpgradeFunction` without a null check, so callers must configure the curve first.

### `SetValueMultiplier`
```cpp
virtual void SetValueMultiplier(const float NewMultiplier);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Upgrade")`; virtual C++ method.
* **Parameters:** `NewMultiplier` — factor to use for future value evaluations; it is not range-validated.
* **Returns:** Nothing.
* **Behavior:** Saves the current multiplier paired with `GetCurrentUpgradeLevel()`, assigns `NewMultiplier` without range validation, and marks the replicated multiplier dirty. Value evaluations at that saved level use the saved prior multiplier; other levels use the new multiplier.

### `ProcessUpgradeInternal`
```cpp
virtual void ProcessUpgradeInternal(AController* InController, APawn* InPawn, float NewUpgradeValue);
```
* **Specifiers:** Protected C++ virtual extension hook.
* **Parameters:** `InController` — controller associated with the purchase; `InPawn` — target pawn; `NewUpgradeValue` — computed value for the next level.
* **Returns:** Nothing.
* **Behavior:** The base implementation is empty. The multicast RPC implementation invokes this method on each participating machine; derive from `ULimenUpgrade` and override it to apply the actual gameplay effect.

### `CurrentLevelChanged`
```cpp
virtual void CurrentLevelChanged();
```
* **Specifiers:** Protected C++ virtual method.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Broadcasts `OnUpgradeApplied` with this object. The server calls it after advancing the level, and `OnRep_CurrentLevel()` calls it when a client receives a changed level.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnUpgradeApplied` (`FUpgradeApplied`) | `FUpgradeApplied(ULimenUpgrade* Upgrade)` | When `CurrentLevelChanged()` runs: after the server advances a level and after clients receive a changed `CurrentLevel`. It is independent of the multicast effect hook. |

## Lifecycle & Usage Notes

- Configure both curves. `CanApplyUpgrade()` checks that both are present, but direct calls to `GetCost()` or `GetUpgradeValue()` do not check for null curves.
- A `MaxLevel` of zero means no configured cap; positive values cap the level. Purchase processing silently returns when eligibility or wallet withdrawal fails; it does not return a success value. The method has no authority guard of its own, so call it on authority with an authority-owned wallet.
- `Multicast_ProcessUpgrade()` is a private reliable `NetMulticast` RPC. Its implementation calls `ProcessUpgradeInternal()` with the controller, pawn, and computed value. The custom `GetFunctionCallspace()` and `CallRemoteFunction()` route RPCs through the outer actor's net driver.
- Because this is a `UObject`, network support alone is insufficient: use an outer actor that replicates and registers this object as a replicated subobject. Controller and pawn references are weak and do not keep those actors alive.
- Override `ProcessUpgradeInternal()` in a concrete upgrade type to implement its effect. The base method intentionally performs no gameplay mutation.
- `OnRep_CurrentLevel()` delegates to `CurrentLevelChanged()`, so client listeners hear the level update separately from `ProcessUpgradeInternal()` being invoked by the multicast RPC.

## Related
* [Upgrades System](limen-upgrades-system-upgrades.md)
* [Upgrades Quick Start](limen-upgrades-quickstart-upgrades.md)
* [Module Overview](limen-upgrades-overview.md)