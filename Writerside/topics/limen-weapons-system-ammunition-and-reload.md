# Ammunition and Reload

| | |
| :--- | :--- |
| **Module** | `LimenWeapons` |
| **Entry Point** | `ALimenWeapon` |
| **Dependencies** | `LimenInteraction` (item base class), `LimenCore` (`NETWORK_PREDICTION`), `Engine`, `NetCore` (push model) |

## Overview & Problem Solved

This system tracks the rounds in a weapon's magazine and refills it. Spare ammunition is not a number on the weapon: each spare round is an `ALimenAmmo` item actor in the owner's `ULimenInventoryComponent`. A reload takes rounds out of the inventory and destroys them. Infinite ammo policies skip the inventory.

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ALimenWeapon`](limen-weapons-api-a-limen-weapon.md) | Holds `CurrentAmmo`, the capacity, the reload timer, and the policy. |
| [`ALimenAmmo`](limen-weapons-api-a-limen-ammo.md) | Item base for ammunition. It adds no members. One actor is one round. |
| `ULimenInventoryComponent` | `LimenInteraction` component on the owner pawn that stores spare rounds. |
| [`EInfiniteAmmoType`](limen-weapons-api-e-infinite-ammo-type.md) | `Disabled`, `InfiniteBullets`, or `InfiniteMagazines`. |
| [`FAmmoData`](limen-weapons-api-f-ammo-data.md) | Blueprint struct with `CurrentAmmo` and `SpareAmmo`. Nothing in the module fills or reads it. |

### Configuration and state

| Member | Default | Access | Description |
| :--- | :--- | :--- | :--- |
| `MagazineCapacity` | `0` | `EditDefaultsOnly`, replicated | Rounds per magazine. At `0` the weapon cannot reload. |
| `InitialAmmo` | `0` | `EditDefaultsOnly` | Loaded at `BeginPlay`, clamped to the capacity. It creates no spare rounds. |
| `CompatibleAmmo` | None | `EditDefaultsOnly`; `GetCompatibleAmmo` | Ammo class taken from the inventory. |
| `ReloadTimeInSeconds` | `0` | `EditDefaultsOnly`; `GetReloadTime` / `SetReloadTime` | Reload duration. `0` or less reloads instantly. |
| `InfiniteAmmoType` | `Disabled` | `EditDefaultsOnly`; getter and setter | Consumption policy. |
| `CurrentAmmo` | `0` | Private, replicated; `GetCurrentAmmo` | Loaded rounds. |

`GetAmmoCountUntilFull()` returns `MagazineCapacity - CurrentAmmo` and asserts that the result is not negative. It does not look at the inventory.

### Policies

| Policy | Shot consumes a round | Fires with an empty magazine | Reload source |
| :--- | :--- | :--- | :--- |
| `Disabled` | Yes | No | Inventory |
| `InfiniteMagazines` | Yes | No | Refills to capacity for free |
| `InfiniteBullets` | No | Yes | Refills to capacity for free |

## Lifecycle & Data Flow

### Initialization

`ALimenWeapon::BeginPlay` clamps `MagazineCapacity` to at least `0`. On the authority it then sets `CurrentAmmo` to `InitialAmmo` within `0..MagazineCapacity`; clients keep the replicated value. It does not broadcast `OnAmmoUpdated`, so read the value when you build your HUD.

### Consumption

`Fire()` calls `DecrementAmmo()` before the fire method. For `Disabled` and `InfiniteMagazines` it subtracts, clamps at `0`, and broadcasts `OnAmmoUpdated`. Zero or negative amounts are ignored.

### Reload

`StartReloading()` is wrapped in `NETWORK_PREDICTION`: it runs on the authority, or on an autonomous proxy that also calls `Server_SetReloadState`.

<!-- TODO: verify NETWORK_PREDICTION role handling; the macro is defined in LimenCore -->

`CanReload()` is checked first:

1. `false` if already reloading, the capacity is `0` or less, or the magazine is full.
2. `true` for either infinite policy.
3. Otherwise `true` only if the owner pawn has an inventory holding at least one `CompatibleAmmo` item. Subclasses of that class count.

If it passes, the weapon sets `bIsReloading` and starts the reload timer. The authority then calls `Multicast_ReloadStart`; a predicting client calls `ReloadStart()` directly. For a duration that is `0` or less, or not finite, the whole reload completes first, and the start notification follows.

When the timer expires:

1. `Reload()` refills the magazine. For `Disabled`, it calls `GetItems(CompatibleAmmo, missing)` on the inventory, adds the number of items returned, and destroys each item actor.
2. It broadcasts `OnAmmoUpdated`.
3. The reload flag and timer are cleared. `IsReloading()` is therefore **still true** inside `OnAmmoUpdated`.

If the inventory holds fewer rounds than needed, the magazine is partially filled.

### Cancellation

`StopReloading()` does nothing unless a reload is active. Otherwise it clears the flag and timer. The authority then calls `Multicast_ReloadCanceled`; a predicting client calls `ReloadCancelled()` directly. No rounds are taken. `Dropped` also stops the reload, without a cancel notification.

### Delegates

| Delegate | Signature | When it fires |
| :--- | :--- | :--- |
| `OnAmmoUpdated` | `FAmmoUpdateDelegate(const int CurrentAmmo)` | After a consuming shot, after `Reload()`, and in `OnRep_CurrentAmmo`. |
| `OnWeaponReload` | `FWeaponReload(ALimenWeapon*, const float ReloadTime)` | From `ReloadStart()`, when a reload is accepted. |
| `OnWeaponReloadCanceled` | `FWeaponReload(ALimenWeapon*, const float ReloadTime)` | From `ReloadCancelled()`, when an active reload is canceled. |

There is no "reload finished" delegate. Use `OnAmmoUpdated`.

Where `ReloadStart()` and `ReloadCancelled()` run:

| Machine | Source of the call |
| :--- | :--- |
| Authority (standalone, listen host, dedicated server) | Its own multicast. |
| Predicting owner client | Direct call. The server's multicast is skipped to avoid a duplicate. |
| Other clients | The server's multicast. |

The skip applies to a non-authority machine where the actor's `Owner` is a locally controlled pawn. If the **server** starts or cancels a reload for a remote player, that player therefore receives neither delegate.

<!-- BUG: A server-initiated reload or cancel never calls ReloadStart/ReloadCancelled on the owning client, because the multicast returns early there -->
<!-- TODO: verify that ALimenItemBase sets the weapon's Owner to the pawn on pickup; if Owner is not a pawn, the early return never triggers and a predicting client is notified twice -->

## Decoupling & Extension Points

| Extension point | Kind | Use it to |
| :--- | :--- | :--- |
| `CanReload` | C++ `virtual`, `BlueprintCallable` | Add reload conditions. Call `Super`. |
| `Reload` | C++ `virtual` `UFUNCTION` | Run logic around a refill. Call `Super`, which is the only way to refill the magazine. |
| `DecrementAmmo` | C++ `virtual` | Change consumption per shot. |
| `ReloadStart`, `ReloadCancelled` | C++ `virtual` | Play and stop reload animations. Call `Super` to keep the delegates. |
| `ALimenAmmo` subclasses | Class | One class per caliber. |

`CurrentAmmo` is private, so a subclass cannot write it. To draw spare ammo from somewhere other than the inventory, such as a counter, use the `InfiniteMagazines` policy, make `CanReload` also check your counter, and deduct from it in `Reload` around the `Super` call. That policy always refills to capacity.

## Limitations & Edge Cases

* **No rollback.** A predicted reload is not canceled if the server rejects the request.
* **Prediction runs the full reload.** An autonomous proxy also runs `Reload()` locally, including the inventory removal and actor destruction. <!-- TODO: verify inventory and Destroy behavior on a predicting client -->
* **No automatic reload.** An empty magazine calls `WeaponFiredWithoutAmmo()` only.
* **Firing is blocked during reload.** A held automatic trigger resumes afterwards. A semi-automatic weapon that already fired needs a new press.
* **Infinite policies ignore ownership.** `CanReload()` is `true` for them even without an owner.
* **Inventory is found on the pawn only.** A component on the controller or player state is not searched.
* **No saving.** The module does not mark ammunition for saving.

## Related

* [Quick Start: Ammunition and Reload](limen-weapons-quickstart-ammunition-and-reload.md)
* [Weapon Firing](limen-weapons-system-weapon-firing.md)
* [Module Overview](limen-weapons-overview.md)
