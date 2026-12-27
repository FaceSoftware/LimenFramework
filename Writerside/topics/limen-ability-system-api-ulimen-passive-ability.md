# ULimenPassiveAbility

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "Abilities/LimenPassiveAbility.h"` |
 **Inherits** | `ULimenAbilityBase` |
 **Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`ULimenPassiveAbility` is an abstract specialization of `ULimenAbilityBase` for behavior that is not explicitly started by an activation request. It inherits the owner binding, world association, network-call routing, and conditional game-object ticking from the base. Subclasses implement their passive behavior in `Tick` or their own lifecycle overrides.

This class declares no additional state or behavior. It does not add an automatic activation event or any active/cooldown state machine; use `ULimenActiveAbility` when those semantics are needed.

## Properties

This class declares no public or protected properties.

## Functions

`ULimenPassiveAbility` declares no functions beyond the inherited `ULimenAbilityBase` API. Its constructor and lifecycle implementation are inherited; the matching private implementation file is empty.

## Lifecycle & Usage Notes

The component owns and initializes passive ability instances just like other `ULimenAbilityBase` objects. To perform periodic passive work, override the inherited `Tick(float DeltaTime)` and rely on the base tick contract: the instance ticks only while initialized, not while paused, and not in the editor. Component deinitialization clears the base's owner/component references.

## Related
* [Abilities System](limen-ability-system-system-abilities.md)
* [Quick Start: Abilities](limen-ability-system-quickstart-abilities.md)
* [ULimenAbilityBase](limen-ability-system-api-ulimen-ability-base.md)