# ULimenUpgradeShopComponent

 | |
 :--- | :--- |
 **Module** | `LimenUpgrades` |
 **Header** | `#include "Components/LimenUpgradeShopComponent.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenUpgradeShopComponent` stores a configured catalog of upgrade classes and builds a current set of offers from that catalog. It replicates the offer list using Unreal's fast-array serializer, exposes a reroll price and affordability check, and can charge a `ULimenCreditsComponent` before replacing the offers.

The shop offers class references, not `ULimenUpgrade` instances. The consumer decides when and how to instantiate an offered class. The component does not own a wallet, execute an upgrade, or provide client-to-server RPCs; call its mutating operations on the server and route client requests through game-specific validated RPCs.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnShopUpdated` | `FShopRerollDelegate` | Empty delegate | `BlueprintAssignable` | Dynamic multicast event carrying this shop and its current offer classes. It broadcasts after `GenerateAvailableUpgrades()`, successful `RerollShop()` and `UpdateShop()`, and when replicated offers are received. |
 `bOnlyAllowSpecificQuantity` | `bool` | `true` | `EditDefaultsOnly, BlueprintReadOnly`, `InlineEditConditionToggle`, `Category="Upgrades"` | When true, the shop selects at most `QuantityAvailable` unique offers; when false, every catalog entry is offered. |
 `QuantityAvailable` | `int32` | `4` | `EditDefaultsOnly, BlueprintReadOnly`, `ClampMin="1"`, `EditCondition="bOnlyAllowSpecificQuantity"`, `Category="Upgrades"` | Requested offer count when the quantity limit is enabled. Runtime generation clamps it between zero and the catalog size. |
 `RerollCost` | `int32` | `500` | `Replicated, EditDefaultsOnly, BlueprintReadOnly`, `ClampMin="0"`, `Category="Upgrades"` | Credit charge for a reroll. It is registered for push-model replication and charged regardless of `bOnlyAllowSpecificQuantity`. |
 `AllUpgrades` | `TArray<TSubclassOf<ULimenUpgrade>>` | Empty | `EditDefaultsOnly, BlueprintReadOnly`, `Category="Upgrades"` | Class catalog from which offers are selected. No upgrade objects are created by the shop. |
 `ReplicatedLimitedAvailableUpgrades` | `FLimenUpgradeArray` | Empty | Private, `ReplicatedUsing=OnRep_LimitedAvailableUpgrades` | Fast-array copy of the current limited offer classes. The container is updated and marked dirty during generation. |
 `LimitedAvailableUpgrades` | `TArray<TSubclassOf<ULimenUpgrade>>` | Empty | Private, `BlueprintReadOnly`, `AllowPrivateAccess=true`, `mutable` | Local array returned by generation and rebuilt from the replicated fast array by `ShopUpdated()`. |
 `Rerolls` | `int32` | `0` | Private, `Replicated` | Number of successful paid rerolls; incremented and marked dirty after the wallet charge succeeds. |

## Functions

### `ULimenUpgradeShopComponent`
```cpp
ULimenUpgradeShopComponent();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** A new component.
* **Behavior:** Enables auto-activation and replication by default, sets quantity limiting on, sets the offer count to four and reroll cost to 500, and initializes the private reroll counter to zero.

### `GetLifetimeReplicatedProps`
```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** C++ override.
* **Parameters:** `OutLifetimeProps` — Unreal's replication-property list.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass implementation and registers `ReplicatedLimitedAvailableUpgrades`, `Rerolls`, and `RerollCost` with unconditional replication, `REPNOTIFY_OnChanged`, and push-model replication enabled.

### `GenerateAvailableUpgrades`
```cpp
const TArray<TSubclassOf<ULimenUpgrade>>& GenerateAvailableUpgrades();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** A const reference to the component's local current-offer array.
* **Behavior:** Checks owner authority, regenerates the replicated and local offer arrays, then calls `ShopUpdated()` to rebuild the local cache and broadcast `OnShopUpdated`. It returns a const reference to that cache; do not call it from an `OnShopUpdated` listener, as the header warns against callback re-entry.

### `GetAllUpgrades`
```cpp
const TArray<TSubclassOf<ULimenUpgrade>>& GetAllUpgrades() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** A const reference to the configured catalog.
* **Behavior:** Returns `AllUpgrades` without filtering, mutation, or object creation.

### `CanRerollShop`
```cpp
bool CanRerollShop(const ULimenCreditsComponent* CreditsComponent) const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** `CreditsComponent` — wallet to check; may be null.
* **Returns:** `true` only when the wallet is non-null and its reported balance is at least `RerollCost`.
* **Behavior:** Performs an affordability comparison only. It does not check authority or change the balance/shop.

### `RerollShop`
```cpp
void RerollShop(ULimenCreditsComponent* CreditsComponent);
```
* **Specifiers:** C++ only.
* **Parameters:** `CreditsComponent` — wallet charged for the reroll; must pass `CanRerollShop()`.
* **Returns:** Nothing.
* **Behavior:** Checks owner authority. If the wallet is null, cannot afford the cost, or rejects the withdrawal, the method returns without changing offers or reroll count. After a successful withdrawal, it increments and marks `Rerolls` dirty, regenerates offers, and calls `ShopUpdated()` to rebuild the local list and broadcast the event.

### `GetRerollCost`
```cpp
int32 GetRerollCost() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Upgrades")`
* **Parameters:** None.
* **Returns:** The configured `RerollCost`.
* **Behavior:** Returns the cost without changing state.

### `UpdateShop`
```cpp
void UpdateShop();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Checks owner authority, regenerates offers without charging the wallet, then calls `ShopUpdated()` to rebuild the local list and broadcast the event.

### `ShopUpdated`
```cpp
virtual void ShopUpdated();
```
* **Specifiers:** Protected C++ virtual method.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empties the local offer cache, copies each class from the replicated fast array into it, and broadcasts `OnShopUpdated` with the resulting list. Called after generation, successful rerolls and updates, and from the replication notification.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnShopUpdated` (`FShopRerollDelegate`) | `FShopRerollDelegate(ULimenUpgradeShopComponent* UpgradeShopComponent, const TArray<TSubclassOf<ULimenUpgrade>>& UpgradesReroll)` | After `GenerateAvailableUpgrades()`, a successful `RerollShop()`, or `UpdateShop()` regenerates offers, and on clients after `OnRep_LimitedAvailableUpgrades()` rebuilds the local list. Failed rerolls do not broadcast. |

## Lifecycle & Usage Notes

- Set `AllUpgrades` to upgrade classes in defaults. Generation returns class references and does not construct upgrades.
- `GenerateAvailableUpgrades()`, `RerollShop()`, and `UpdateShop()` check the owning actor's authority; they are not RPCs. The caller must validate and forward client requests to the server.
- With quantity limiting enabled, the requested count is clamped to `[0, AllUpgrades.Num()]` and unique indices are selected through `ULimenGlobalRandomStreamSubsystem::Get()->GenerateRandomUniqueNumbers()`. With limiting disabled, the full catalog is copied in order. An empty catalog yields no offers.
- The replicated offer entries use `FLimenUpgradeArray` fast-array serialization. `OnRep_LimitedAvailableUpgrades()` invokes `ShopUpdated()` on the receiving side to rebuild the non-replicated local cache and notify listeners.
- `CanRerollShop()` only compares balance to cost. `RerollShop()` performs the authority check and actual withdrawal; neither method implements a network request path.
- `Rerolls` advances only after a paid reroll is successfully withdrawn; free calls to `UpdateShop()` and initial generation do not increment it.
- The replicated offer data and reroll count/cost are registered in `GetLifetimeReplicatedProps()`. Offer generation and mutations require owner authority and are not client RPCs.

## Related
* [Upgrade Shop System](limen-upgrades-system-upgrade-shop.md)
* [Upgrade Shop Quick Start](limen-upgrades-quickstart-upgrade-shop.md)
* [FLimenUpgradeArray API](limen-upgrades-api-flimen-upgrade-array.md)
* [FLimenUpgradeArrayItem API](limen-upgrades-api-flimen-upgrade-array-item.md)
* [Module Overview](limen-upgrades-overview.md)