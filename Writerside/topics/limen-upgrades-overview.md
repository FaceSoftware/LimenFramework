# LimenUpgrades

 | |
 :--- | :--- |
 **Plugin** | `LimenCore` (Limen Core, engine `5.3`) |
 **Module Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Public Dependencies** | `Core`, `CoreUObject`, `Engine`, `NetCore`, `LimenCore`, `LimenSaveSystem`, `LimenWidgets` |
 **Private Dependencies** | `Slate`, `SlateCore`, `UMG`, `LimenGlobalRandomStream` |

## Overview

`LimenUpgrades` provides the building blocks of a purchasable-upgrade loop: a replicated credit balance, levelled upgrade objects with curve-driven cost and value, and a shop that picks which upgrade classes to offer.

The three pieces are deliberately loose. None of them creates or owns another:

1. Your game code puts a `ULimenCreditsComponent` on an actor and deposits credits.
2. Your game code puts a `ULimenUpgradeShopComponent` on an actor and asks it to generate offers. Offers are **classes**, not instances.
3. When a player picks an offer, your game code creates (or reuses) a `ULimenUpgrade` instance of that class and calls `ProcessUpgrade` with the wallet. The upgrade charges the wallet and applies its effect.

The module has no subsystem, developer settings, Gameplay Tags, or INI entries. `FLimenUpgradesModule::StartupModule` and `ShutdownModule` are empty.

The module does not save balances or upgrade levels, and it ships no UI. `LimenSaveSystem` and `LimenWidgets` are declared as public dependencies, but no source file in the module includes a header from either.

<warning>
<p>The header of <code>ULimenUpgrade</code> marks the class as <b>work in progress</b>: it may be broken or only partially implemented. Test it in your own networked setup before relying on it.</p>
</warning>

## Systems

 System | Entry Point | Description | Guides |
 :--- | :--- | :--- | :--- |
 Credits | `ULimenCreditsComponent` | Replicated balance with server-side deposit and withdrawal. | [Architecture](limen-upgrades-system-credits.md), [Quick Start](limen-upgrades-quickstart-credits.md) |
 Upgrades | `ULimenUpgrade` | Levelled, replicated upgrade object with curve-driven cost and value. | [Architecture](limen-upgrades-system-upgrades.md), [Quick Start](limen-upgrades-quickstart-upgrades.md) |
 Upgrade Shop | `ULimenUpgradeShopComponent` | Replicated list of offered upgrade classes, with paid rerolls. | [Architecture](limen-upgrades-system-upgrade-shop.md), [Quick Start](limen-upgrades-quickstart-upgrade-shop.md) |

## Public Types

Each public class and struct has a dedicated API page. Delegate types are documented with the component or object that declares and broadcasts them.

 Type | Kind | Header | API Reference |
 :--- | :--- | :--- | :--- |
 `ULimenCreditsComponent` | `UActorComponent` | `Components/LimenCreditsComponent.h` | [API](limen-upgrades-api-ulimen-credits-component.md) |
 `FCreditsUpdate` | Dynamic multicast delegate | `Components/LimenCreditsComponent.h` | [Declaring component](limen-upgrades-api-ulimen-credits-component.md) |
 `ULimenUpgrade` | `UObject` | `Upgrades/LimenUpgrade.h` | [API](limen-upgrades-api-ulimen-upgrade.md) |
 `FUpgradeApplied` | Dynamic multicast delegate | `Upgrades/LimenUpgrade.h` | [Declaring object](limen-upgrades-api-ulimen-upgrade.md) |
 `ULimenUpgradeShopComponent` | `UActorComponent` | `Components/LimenUpgradeShopComponent.h` | [API](limen-upgrades-api-ulimen-upgrade-shop-component.md) |
 `FLimenUpgradeArray` | `USTRUCT`, `FFastArraySerializer` | `Components/LimenUpgradeShopComponent.h` | [API](limen-upgrades-api-flimen-upgrade-array.md) |
 `FLimenUpgradeArrayItem` | `USTRUCT`, `FFastArraySerializerItem` | `Components/LimenUpgradeShopComponent.h` | [API](limen-upgrades-api-flimen-upgrade-array-item.md) |
 `FShopRerollDelegate` | Dynamic multicast delegate | `Components/LimenUpgradeShopComponent.h` | [Declaring component](limen-upgrades-api-ulimen-upgrade-shop-component.md) |
 `FLimenUpgradesModule` | `IModuleInterface` | `LimenUpgrades.h` | [API](limen-upgrades-api-flimen-upgrades-module.md) |

## Consumer Build Setup

```csharp
PublicDependencyModuleNames.AddRange(new string[]
{
    "Core", "CoreUObject", "Engine",
    "LimenUpgrades"
});
```

The modules whose headers appear in the public headers (`Engine`, `NetCore`, and `LimenCore`) are public dependencies of `LimenUpgrades`, so including those headers needs no extra entries. List a module yourself if your own code calls its API directly.

## Networking at a Glance

- All state changes are meant to happen on the server. The mutating functions of both components guard this with `check()`, which is compiled out in builds without checks (Shipping by default). `ULimenUpgrade` has no authority guard of its own.
- No server RPCs are provided. Route client purchase and reroll requests through your own `Server` RPC and validate them there.
- `ULimenUpgrade` is a `UObject`. It replicates only if its owning actor registers it as a replicated subobject.

## Automation Tests

The module includes tests under `Private/Tests/`, compiled when `WITH_DEV_AUTOMATION_TESTS` is set. Run them from the editor's automation window with the filter `Limen.Upgrades`.

 Test | Covers |
 :--- | :--- |
 `Limen.Upgrades.Credits.Transactions` | Deposit multiplier flooring, rejected and exact withdrawals, negative deposits, multipliers, and withdrawals, balance string. |
 `Limen.Upgrades.MultiplierHistory` | Level `0` queries before any multiplier change, then cost and value multiplier history. |
 `Limen.Upgrades.PurchaseAndLimits` | Purchase validation, payment, level progression, maximum level. |
 `Limen.Upgrades.Shop.Generation` | Limited, unlimited, empty, and clamped offer generation. |
 `Limen.Upgrades.Shop.RerollAffordability` | Reroll affordability and charging. |

None of these tests covers client replication.

## Related

* [Limen Core](limen-core-overview.md)
