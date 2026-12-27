# UBTDecorator_RandomChance

 | |
 :--- | :--- |
 **Module** | `LimenGlobalRandomStream` |
 **Header** | `#include "BTDecorators/BTDecorator_RandomChance.h"` |
 **Inherits** | `UBTDecorator` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`UBTDecorator_RandomChance` is a Behavior Tree condition node that uses the shared random stream to decide whether execution may pass through the decorated branch. Its threshold can be represented by `FValueOrBBKey_Float`, and its random value is drawn from the configured minimum and maximum. Use it for a stochastic branch decision in a Behavior Tree rather than for a deterministic game-rule condition.

The decorator samples each time Unreal evaluates its raw condition. It does not maintain a per-node random generator or replicate the result; it consumes the process-wide subsystem sequence.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ChanceToSucceedBlackboardKey` | `FValueOrBBKey_Float` | Not explicitly initialized by the constructor | `EditAnywhere` | Threshold obtained with `GetValue` using the owner Behavior Tree's Blackboard component. The value is not clamped by the decorator. |
 `MinRandomValueRange` | `float` | `0` | `EditAnywhere` | Lower endpoint passed to `RandomFloatRange`; endpoints are normalized by the subsystem if needed. |
 `MaxRandomValueRange` | `float` | `1.0` | `EditAnywhere` | Upper endpoint passed to `RandomFloatRange`; endpoints are normalized by the subsystem if needed. |

## Functions

### `UBTDecorator_RandomChance`

```cpp
UBTDecorator_RandomChance();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Initializes `MinRandomValueRange` to `0` and `MaxRandomValueRange` to `1.f`, and sets the Behavior Tree node label to `Random Chance`. It does not explicitly initialize `ChanceToSucceedBlackboardKey`.

### `CalculateRawConditionValue`

```cpp
virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
```
* **Specifiers:** C++ override of `UBTDecorator::CalculateRawConditionValue`.
* **Parameters:** `OwnerComp` — Behavior Tree component whose Blackboard provides the optional threshold; `NodeMemory` — node memory passed to the base condition implementation.
* **Returns:** `false` if the base condition is false; otherwise returns whether the sampled random value is less than or equal to the threshold.
* **Behavior:** Calls the base implementation first and immediately fails if it returns false. It reads the threshold using `ChanceToSucceedBlackboardKey.GetValue(OwnerComp.GetBlackboardComponent())`, draws from `ULimenGlobalRandomStreamSubsystem::Get()->RandomFloatRange(MinRandomValueRange, MaxRandomValueRange)`, and compares the draw using `<=`. The subsystem normalizes reversed range endpoints. The decorator performs no threshold or range validation.

## Lifecycle & Usage Notes

Configure the threshold and range in the Behavior Tree editor. The constructor defaults the sampled range to `[0, 1]`; an unchanged threshold selector is not explicitly initialized by this class. A missing or unsuitable Blackboard setup is not handled explicitly in this implementation. The node consumes the global stream on each evaluation that passes the base condition, so its result sequence depends on the order in which the subsystem is used elsewhere.

## Related
* [Behavior Tree Nodes System](limen-global-random-stream-system-behavior-tree-nodes.md)
* [Behavior Tree Nodes Quick Start](limen-global-random-stream-quickstart-behavior-tree-nodes.md)
* [Global Random Stream Subsystem API](limen-global-random-stream-api-ulimen-global-random-stream-subsystem.md)