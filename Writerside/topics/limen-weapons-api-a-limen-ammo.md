# ALimenAmmo

 | |
 :--- | :--- |
 **Module** | `LimenWeapons` |
 **Header** | `#include "Actors/LimenAmmo.h"` |
 **Inherits** | `ALimenItemBase` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenAmmo` is the weapons module's ammo-item base type. Weapons refer to an ammo subclass through their compatible-ammo class and use matching inventory items to refill their magazines. The class itself adds no properties or behavior to `ALimenItemBase`; derive from it when creating ammunition item classes that weapons can match.

## Properties

This class declares no properties.

## Functions

This class declares no functions; its item behavior is inherited from `ALimenItemBase`.

## Lifecycle & Usage Notes

The implementation file contains no additional behavior. Magazine transfer is performed by [`ALimenWeapon`](limen-weapons-api-a-limen-weapon.md), which consumes compatible inventory items and destroys the transferred item actors.

## Related
* [Ammunition and Reload](limen-weapons-system-ammunition-and-reload.md)
* [Reload from inventory](limen-weapons-quickstart-ammunition-and-reload.md)
* [Module Overview](limen-weapons-overview.md)