# UBTService_ReadAbilityState

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "BTServices/BTService_ReadAbilityState.h"` |
 **Inherits** | `UBTService` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`UBTService_ReadAbilityState` periodically reads an active ability UObject from one blackboard object key and writes `IsActive()` to a Boolean blackboard key. It supports using ability state as a Behavior Tree condition without polling the ability manually in each task.

The input must point to a `ULimenActiveAbility` (not merely any base ability), and the output key must be Boolean. The service silently returns if either selector has no selected key or if the object is null/not an active ability.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `KeyToStoreValue` | `FBlackboardKeySelector` | Default selector | `EditAnywhere` | Output Boolean key receiving the active state. The runtime implementation uses this as output despite its header comment describing it as the ability object key. |
 `AbilityInstanceKey` | `FBlackboardKeySelector` | Default selector | `EditAnywhere` | Input object key read and cast to `ULimenActiveAbility`. |

## Functions

### `UBTService_ReadAbilityState`

```cpp
UBTService_ReadAbilityState();
```
* **Specifiers:** `C++ only`
* **Behavior:** Sets node name to `Read Ability State`, exposes tick-on-search-start in editor builds, and enables become-relevant, tick, and cease-relevant notifications.

### `InitializeFromAsset`

```cpp
virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
```
* **Specifiers:** `C++ only`
* **Parameters:** Behavior Tree asset containing the associated blackboard asset.
* **Behavior:** Calls the superclass and resolves both key selectors against the asset's blackboard.

### `OnBecomeRelevant`

```cpp
virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
```
* **Specifiers:** `C++ only`
* **Behavior:** Calls only the superclass. State is written in `TickNode`, not on relevance transition.

### `TickNode`

```cpp
virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
```
* **Specifiers:** `C++ only`
* **Behavior:** Calls the superclass; returns if the input or output selector is `None`; reads the selected object, casts it to `ULimenActiveAbility`, and returns if the cast fails. Otherwise writes `Ability->IsActive()` to the selected output Boolean key. The implementation assumes a valid blackboard component.

## Lifecycle & Usage Notes

Set `AbilityInstanceKey` to an object key containing an active ability and `KeyToStoreValue` to a Boolean key. The selectors are resolved when the Behavior Tree initializes from its asset. The service writes only while ticking; it does not initialize, activate, or own the selected ability.

## Related
* [Behavior Tree Integration System](limen-ability-system-system-behavior-tree-integration.md)
* [Quick Start: Behavior Tree Integration](limen-ability-system-quickstart-behavior-tree-integration.md)
* [ULimenActiveAbility](limen-ability-system-api-ulimen-active-ability.md)