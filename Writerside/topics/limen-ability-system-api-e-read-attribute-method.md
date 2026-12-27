# EReadAttributeMethod

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "BTServices/BTService_ReadAttributeValue.h"` |
 **Inherits** | Plain scoped enum |
 **Reflection** | `UENUM()` |

## Purpose & Role

`EReadAttributeMethod` selects the representation that `UBTService_ReadAttributeValue` writes into its float blackboard key. It provides three scales so downstream Behavior Tree logic can compare an attribute's native units, its normalized proportion, or its 0–100 percentage without changing the attribute itself.

The enum is reflected for use in the Behavior Tree service's editor property. The service defaults to `Fraction`.

## Properties

This enum has no properties.

## Values

 Name | Value | Description |
 :--- | :--- | :--- |
 `Literal` | `0` | Writes the current value in its native units using `GetCurrentValue()`. |
 `Fraction` | `1` | Writes the normalized value using `GetCurrentValueNormalized()` (normally 0–1 for a positive maximum). |
 `Percentage` | `2` | Writes the percentage using `GetCurrentValueAsPercentage()` (normally 0–100 for a positive maximum). |

## Lifecycle & Usage Notes

Choose the value that matches the scale expected by the Behavior Tree's comparisons. Fraction and percentage modes use the base getters, which return zero when the maximum is nearly zero. The enum is read by `UBTService_ReadAttributeValue::TickNode` and does not itself convert or validate values.

## Related
* [Behavior Tree Integration System](limen-ability-system-system-behavior-tree-integration.md)
* [Quick Start: Behavior Tree Integration](limen-ability-system-quickstart-behavior-tree-integration.md)
* [UBTService_ReadAttributeValue](limen-ability-system-api-ubtservice-read-attribute-value.md)