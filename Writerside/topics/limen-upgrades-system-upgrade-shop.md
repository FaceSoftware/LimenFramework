# Upgrade Shop

 | |
 :--- | :--- |
 **Module** | `LimenUpgrades` |
 **Entry Point** | `ULimenUpgradeShopComponent` |
 **Dependencies** | `Core`, `CoreUObject`, `Engine`, `NetCore` (fast array, push model), `LimenCore`, `LimenGlobalRandomStream` |

## Overview & Problem Solved

The shop decides **which upgrades are on offer**. From a configured catalog it picks a set of upgrade classes, replicates that set to clients, and charges a [Credits](limen-upgrades-system-credits.md) wallet to draw a new one.

It does not sell anything. Buying an offer means creating a [`ULimenUpgrade`](limen-upgrades-system-upgrades.md) instance of the offered class and calling `ProcessUpgrade`. The shop never removes purchased offers and never filters out maxed upgrades.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenUpgradeShopComponent`](limen-upgrades-api-ulimen-upgrade-shop-component.md) | Holds the catalog, generates offers, handles rerolls. |
 [`FLimenUpgradeArray`](limen-upgrades-api-flimen-upgrade-array.md) | Fast-array container that replicates the offers. |
 [`FLimenUpgradeArrayItem`](limen-upgrades-api-flimen-upgrade-array-item.md) | One offer: a `TSubclassOf<ULimenUpgrade>`. |
 `FShopRerollDelegate` | Delegate type of `OnShopUpdated`: `(ULimenUpgradeShopComponent*, const TArray<TSubclassOf<ULimenUpgrade>>&)`. |
 `ULimenGlobalRandomStreamSubsystem` | External source of the unique random indices. |

### Configuration

 Property | Type | Default | Meaning |
 :--- | :--- | :--- | :--- |
 `AllUpgrades` | `TArray<TSubclassOf<ULimenUpgrade>>` | empty | The catalog. |
 `bOnlyAllowSpecificQuantity` | `bool` | `true` | Offer a random subset instead of the whole catalog. |
 `QuantityAvailable` | `int32` | `4` | Size of the subset (editor minimum `1`). |
 `RerollCost` | `int32` | `500` | Price of `RerollShop` (editor minimum `0`). Replicated with the push model. |

All are protected, `EditDefaultsOnly`, and `BlueprintReadOnly`. In the editor, `QuantityAvailable` is editable only while `bOnlyAllowSpecificQuantity` is on. `RerollCost` is charged in both modes.

### State

 Member | Meaning |
 :--- | :--- |
 `ReplicatedLimitedAvailableUpgrades` | Replicated offers, with `OnRep_LimitedAvailableUpgrades`. |
 `LimitedAvailableUpgrades` | Local copy of the offers. Readable from Blueprint; no C++ getter. |
 `Rerolls` | Replicated count of successful paid rerolls. Private, with no accessor; nothing in the module reads it. |

### Operations

 Function | Blueprint | Authority check | Broadcasts on server | Charges |
 :--- | :--- | :--- | :--- | :--- |
 `UpdateShop()` | Callable | Yes | Yes | No |
 `RerollShop(Wallet)` | C++ only | Yes | Yes | Yes |
 `GenerateAvailableUpgrades()` | C++ only | Yes | Yes | No |
 `CanRerollShop(Wallet)` | Callable | No | - | - |
 `GetRerollCost()` | Callable | No | - | - |
 `GetAllUpgrades()` | C++ only | No | - | - |

## Lifecycle & Data Flow

### 1. Initialization

The constructor enables auto-activation and replication and sets the defaults above. There is **no `BeginPlay` logic**: the shop is empty until the server calls `UpdateShop`, `GenerateAvailableUpgrades`, or `RerollShop`.

### 2. Offer Generation

All three server paths run the same internal routine:

1. The offer count is `Clamp(QuantityAvailable, 0, AllUpgrades.Num())` when limited, otherwise `AllUpgrades.Num()`.
2. Both offer lists are cleared and the fast array is marked dirty.
3. If the count is `0`, generation stops.
4. When limited, `GenerateRandomUniqueNumbers(0, AllUpgrades.Num() - 1, Count)` picks the indices, even if the count equals the catalog size. When unlimited, the catalog is used in order.
5. Each chosen class is added to the fast array, its item marked dirty, and pushed to the local list.

<!-- TODO: verify that ULimenGlobalRandomStreamSubsystem::GenerateRandomUniqueNumbers treats both bounds as inclusive and returns no duplicates (defined outside this module) -->

### 3. Reroll

`RerollShop` checks authority, then returns without doing anything if `CanRerollShop` is `false` or the withdrawal of `RerollCost` fails. Otherwise it increments `Rerolls`, generates new offers, and calls `ShopUpdated()`. The wallet's `OnCreditsUpdated` therefore fires **before** the offers change.

### 4. Notification and Replication

`ShopUpdated()` rebuilds `LimitedAvailableUpgrades` from the fast array and broadcasts `OnShopUpdated`. All three server paths call it. `GenerateAvailableUpgrades` then returns a reference to that local list. On clients, `OnRep_LimitedAvailableUpgrades` calls `ShopUpdated()` when new offers arrive.

The offers, `Rerolls`, and `RerollCost` are registered for push-model replication with no condition, so every client that receives the owning actor sees the same offers. For per-player shops, put the component on an actor relevant only to its owner, or on the player's own `PlayerState` or controller.

<!-- TODO: verify that FLimenUpgradeArray delta serialization is enabled by DECLARE_STRUCT_OPS_TYPE_TRAITS (macro defined outside this module) -->
<!-- TODO: verify client updates with push model enabled; ReplicatedLimitedAvailableUpgrades is push-based but never passed to MARK_PROPERTY_DIRTY_FROM_NAME -->

### 5. Teardown

There is no teardown logic. The component holds only class references.

## Decoupling & Extension Points

- **`OnShopUpdated`** (`BlueprintAssignable`): refresh UI here.
- **`virtual void ShopUpdated()`** (protected): override in C++ and call `Super` first, which rebuilds the local list.
- **`AllUpgrades`**: protected, so a subclass can change the catalog at runtime on the server.
- **`RerollCost`**: protected, so a subclass can change the price at runtime. It is push-based, so the change must be marked with `MARK_PROPERTY_DIRTY_FROM_NAME(ULimenUpgradeShopComponent, RerollCost, this)`.
- **Random seed:** offers come from the global random stream, so seeding that stream affects them.

The selection routine `UpdateShopInternal` is private and not virtual. Weighting, rarity, or filtering cannot be injected there.

## Limitations & Edge Cases

- **`GenerateAvailableUpgrades` is not a getter.** Every call draws again and broadcasts. The returned reference points at the local list, so copy it if you need the old offers after a later update.
- **No re-entrant updates.** The header forbids calling `GenerateAvailableUpgrades` from an `OnShopUpdated` callback. Each update broadcasts again, so calling it or `UpdateShop` there recurses without end.
- **Rejected rerolls are silent.** `RerollShop` returns `void`. Call `CanRerollShop` first if you need to report the result.
- **Fixed price.** `Rerolls` does not affect `RerollCost`.
- **No Blueprint paid reroll.** Only the free `UpdateShop` is exposed for changing offers.
- **Order on clients.** Unreal fast arrays do not guarantee item order, so do not identify an offer by its index across the network.
- **Duplicates and nulls.** Uniqueness is by catalog index. A class listed twice can be offered twice, and empty entries can be offered as null.
- **Unlimited mode.** A reroll returns the same list, still at full price.

## Related

* [Quick Start: Upgrade Shop](limen-upgrades-quickstart-upgrade-shop.md)
* [Module Overview](limen-upgrades-overview.md)
