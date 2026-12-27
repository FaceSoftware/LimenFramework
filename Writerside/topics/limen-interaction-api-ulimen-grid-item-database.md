# ULimenGridItemDatabase

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "DataAssets/LimenGridItemDatabase.h"` |
 **Inherits** | `UDataAsset` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenGridItemDatabase` is the data asset that maps `ILimenInventoryItem` actor classes to grid dimensions, icons and stack rules. Assign one to each `ULimenGridInventoryComponent` that needs item placement. The component cannot place items without a database or without a matching item definition.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ItemDefinitions` | `TSet<FGridItemDefinition>` | Empty | `UPROPERTY(EditAnywhere)` | Per-class definitions consumed by grid inventories. Set hashing/equality are based on item class. |

## Functions

### `GetItemDefinition`
```cpp
const FGridItemDefinition* GetItemDefinition(const TScriptInterface<ILimenInventoryItem>& InItem) const;
```
* **Specifiers:** C++ only
* **Parameters:** `InItem` — Item interface; the method handles an empty interface or missing actor.
* **Returns:** Pointer to the matching class definition, or null when the interface/actor is absent or no definition matches.
* **Behavior:** Constructs a class-keyed definition from the actor and searches the definition set by hash.

### `GetItemDefinitionChecked`
```cpp
const FGridItemDefinition& GetItemDefinitionChecked(const TScriptInterface<ILimenInventoryItem>& InItem) const;
```
* **Specifiers:** C++ only
* **Parameters:** `InItem` — Must be a valid inventory item with a valid actor and configured definition.
* **Returns:** Const reference to the matching definition.
* **Behavior:** Performs the same class/hash lookup and uses `check` to assert that a definition exists. Unlike `GetItemDefinition`, it dereferences the item actor before validating either pointer; do not call it with an empty interface or invalid actor.

## Lifecycle & Usage Notes

Create and populate the asset before assigning it to the grid component. Class equality ignores all other definition fields, so a `TSet` cannot distinguish two entries with the same item class but different size/icon/stack rules.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [Grid Inventory Quick Start](limen-interaction-quickstart-grid-inventory.md)
* [FGridItemDefinition](limen-interaction-api-fgrid-item-definition.md)
* [ULimenGridInventoryComponent](limen-interaction-api-ulimen-grid-inventory-component.md)