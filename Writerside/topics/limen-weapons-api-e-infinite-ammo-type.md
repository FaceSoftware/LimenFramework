# EInfiniteAmmoType

 | |
 :--- | :--- |
 **Module** | `LimenWeapons` |
 **Header** | `#include "Actors/LimenWeapon.h"` |
 **Inherits** | Scoped `uint8` enum |
 **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

`EInfiniteAmmoType` controls how an `ALimenWeapon` consumes or replenishes its magazine. It affects both the firing-side decrement and the reload-side transfer; the selected policy is stored on the weapon and replicated.

## Values

 Name | Value | Behavior |
 :--- | :--- | :--- |
 `Disabled` | `0` | Normal mode: each shot decrements loaded ammo, and reload requires compatible items in the owner's inventory. |
 `InfiniteBullets` | `1` | Firing does not decrement the current magazine; reload fills the magazine to capacity without inventory transfer. |
 `InfiniteMagazines` | `2` | Firing consumes magazine rounds, while reload fills the magazine without consuming spare ammo. |

## Lifecycle & Usage Notes

`ALimenWeapon::CanFire` bypasses the positive-ammo check only for `InfiniteBullets`. For `InfiniteMagazines`, shots still need rounds in the current magazine, but reload is permitted without matching inventory ammunition.

## Related
* [`ALimenWeapon` API Reference](limen-weapons-api-a-limen-weapon.md)
* [Ammunition and Reload](limen-weapons-system-ammunition-and-reload.md)