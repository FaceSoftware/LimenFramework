# FAmmoData

 | |
 :--- | :--- |
 **Module** | `LimenWeapons` |
 **Header** | `#include "Actors/LimenWeapon.h"` |
 **Inherits** | Plain C++ struct |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FAmmoData` is a Blueprint-visible value struct containing loaded and spare ammunition counts. It is not referenced by the weapons module's runtime implementation; the weapon tracks loaded ammo directly and obtains spare rounds from inventory. Treat this struct as a data container only, not as the authoritative state of an `ALimenWeapon`.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `CurrentAmmo` | `int` | `0` | `BlueprintReadOnly` | Number of rounds loaded in a weapon. |
 `SpareAmmo` | `int` | `0` | `BlueprintReadOnly` | Compatible rounds available outside the magazine. |

## Lifecycle & Usage Notes

The struct has no declared methods or ownership requirements. Its two integer fields are Blueprint-readable and are not mutated by module code.

## Related
* [`ALimenWeapon` API Reference](limen-weapons-api-a-limen-weapon.md)
* [Ammunition and Reload](limen-weapons-system-ammunition-and-reload.md)