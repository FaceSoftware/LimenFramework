# UBTService_ReadAttributeValue

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "BTServices/BTService_ReadAttributeValue.h"` |
 **Inherits** | `UBTService` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`UBTService_ReadAttributeValue` periodically obtains an attribute UObject from the blackboard, converts its current value using a selected scale, and writes the result to a float blackboard key. The scale may be literal units, a normalized fraction, or a percentage. It is intended for Behavior Tree conditions and decorators that consume a numeric meter value.

This service reads an existing attribute and does not own, initialize, mutate, or replicate it. The object key must contain a `ULimenAttributeBase`; invalid or null objects cause the tick to return without writing a new output value.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `AttributeInstanceKey` | `FBlackboardKeySelector` | Default selector | `EditAnywhere` | Input object key containing the attribute instance. |
 `KeyToStoreValue` | `FBlackboardKeySelector` | Default selector | `EditAnywhere` | Output float key receiving the selected representation of current value. |
 `ReadValueMethod` | `EReadAttributeMethod` | `Fraction` | `EditAnywhere` | Conversion mode; constructor selects normalized fraction by default. |

## Functions

### `UBTService_ReadAttributeValue`

```cpp
UBTService_ReadAttributeValue();
```
* **Specifiers:** `C++ only`
* **Behavior:** Sets node name to `Read Attribute Value`, exposes tick-on-search-start in editor builds, selects `Fraction`, and enables become-relevant, tick, and cease-relevant notifications.

### `InitializeFromAsset`

```cpp
virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
```
* **Specifiers:** `C++ only`
* **Parameters:** Behavior Tree asset containing the associated blackboard asset.
* **Behavior:** Calls the superclass and resolves both selectors against the asset's blackboard.

### `OnBecomeRelevant`

```cpp
virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
```
* **Specifiers:** `C++ only`
* **Behavior:** Calls only the superclass; the output is populated by the periodic tick.

### `TickNode`

```cpp
virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
```
* **Specifiers:** `C++ only`
* **Behavior:** Calls the superclass; returns if either selector is `None`; gets and casts the input object to `ULimenAttributeBase`; returns without writing if the cast fails. It selects `GetCurrentValue()`, `GetCurrentValueNormalized()`, or `GetCurrentValueAsPercentage()` for `Literal`, `Fraction`, or `Percentage`, respectively, then stores the float. The implementation assumes a valid blackboard component and does not validate key types at runtime.

## Lifecycle & Usage Notes

Resolve the input key to an object key populated with an attribute and the output to a float key. The default normalized representation divides current value by maximum, and the base getter returns zero when the maximum is nearly zero. With invalid/null objects, the previous blackboard value remains unchanged.

## Related
* [Behavior Tree Integration System](limen-ability-system-system-behavior-tree-integration.md)
* [Quick Start: Behavior Tree Integration](limen-ability-system-quickstart-behavior-tree-integration.md)
* [EReadAttributeMethod](limen-ability-system-api-e-read-attribute-method.md)
* [ULimenAttributeBase](limen-ability-system-api-ulimen-attribute-base.md)