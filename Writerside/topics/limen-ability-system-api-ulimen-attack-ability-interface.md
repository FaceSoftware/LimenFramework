# ULimenAttackAbilityInterface

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "Interfaces/LimenAttackAbilityInterface.h"` |
 **Inherits** | `UInterface` |
 **Reflection** | `UINTERFACE(NotBlueprintable)` |

## Purpose & Role

`ULimenAttackAbilityInterface` is the reflected Unreal interface type paired with `ILimenAttackAbilityInterface`. It provides the UObject/UHT representation that allows native classes to advertise the attack-ability contract through Unreal reflection.

This generated interface class declares no gameplay methods or state; the callable damage and range functions are declared on the companion `I` interface. `NotBlueprintable` marks the interface as not intended for Blueprint implementation.

## Properties

This reflected interface declares no properties.

## Functions

`ULimenAttackAbilityInterface` declares no functions beyond Unreal's generated `UInterface` base API.

## Lifecycle & Usage Notes

Use the paired `ILimenAttackAbilityInterface` when implementing or querying the attack contract from native code. The module contains no separate `.cpp` implementation for this reflection wrapper.

## Related
* [Abilities System](limen-ability-system-system-abilities.md)
* [Quick Start: Abilities](limen-ability-system-quickstart-abilities.md)
* [ILimenAttackAbilityInterface](limen-ability-system-api-ilimen-attack-ability-interface.md)