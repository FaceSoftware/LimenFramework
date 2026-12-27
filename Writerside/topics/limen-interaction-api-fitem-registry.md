# FItemRegistry

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/LimenInventoryComponent.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FItemRegistry` is the local inventory component's per-class bucket. `ULimenInventoryComponent` groups item-interface instances under a soft class reference, enabling class-based queries while preserving individual actor instances. It is an implementation data record, not a standalone inventory API.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ItemClass` | `TSoftClassPtr<AActor>` | Null soft class | `UPROPERTY()` | Actor class used to identify the registry. The implementation loads it synchronously during class lookup. |
 `ItemInstances` | `TArray<TScriptInterface<ILimenInventoryItem>>` | Empty | `UPROPERTY()` | Item instances currently held in this class bucket. |

## Functions

### `FItemRegistry`
```cpp
FItemRegistry() = default;
FItemRegistry(const FItemRegistry& Other) = default;
```
* **Specifiers:** C++ constructors
* **Parameters:** `Other` — Registry to copy for the copy constructor.
* **Returns:** An empty default registry or a copied registry.
* **Behavior:** The default constructor leaves the reflected fields default initialized; the copy constructor copies the class and instance array.

## Lifecycle & Usage Notes

Registries are stored transiently in `ULimenInventoryComponent`; their runtime contents are mirrored through `FLimenReplicatedInventoryArray` rather than by replicating this registry object directly. Class matching for removal is exact in `FindItemRegistry`, while read queries may match child classes.

## Related
* [Inventory](limen-interaction-system-inventory.md)
* [ULimenInventoryComponent](limen-interaction-api-ulimen-inventory-component.md)