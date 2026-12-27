# FGridItemDefinition

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "DataAssets/LimenGridItemDatabase.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FGridItemDefinition` describes how one inventory item class occupies and stacks in a two-dimensional grid. A `ULimenGridItemDatabase` stores these definitions, and `ULimenGridInventoryComponent` uses them to validate placement, calculate rotated footprints, enforce stack limits and provide item icons to grid UI.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Class` | `TSubclassOf<AActor>` | `nullptr` | `UPROPERTY(EditAnywhere, meta=(MustImplement="/Script/LimenInteraction.LimenInventoryItem"))` | Actor class to which this definition applies. Equality and hashing use this class only. |
 `Size` | `FIntVector2` | `(1,1)` | `UPROPERTY(EditAnywhere)` | Width and height in cells before rotation. |
 `Icon` | `FSlateBrush` | Default brush with transparent tint | `UPROPERTY(EditAnywhere)` | Brush used by the grid inventory widget for the item. |
 `bCanStack` | `bool` | `false` | `UPROPERTY(EditAnywhere)` | Enables placing same-class instances into a shared root cell. |
 `StackLimit` | `int32` | `2` | `UPROPERTY(EditAnywhere, meta=(EditCondition="bCanStack", ClampMin=2))` | Maximum items permitted in a stack when stacking is enabled. |

## Functions

### `FGridItemDefinition`
```cpp
FGridItemDefinition();
explicit FGridItemDefinition(const TScriptInterface<ILimenInventoryItem>& Item);
```
* **Specifiers:** C++ constructors
* **Parameters:** `Item` — Optional inventory item used to set the definition class.
* **Returns:** A default one-cell non-stackable definition or an item-derived definition.
* **Behavior:** The default constructor initializes the class to null, dimensions to one cell, transparent icon tint, stacking disabled and stack limit two. The item constructor sets `Class` from the implementing actor when both interface and actor exist; other fields retain their member defaults.

### Equality operators
```cpp
bool operator==(const FGridItemDefinition& Other) const;
bool operator==(const TScriptInterface<ILimenInventoryItem>& Item) const;
bool operator==(const TSubclassOf<AActor>& InClass) const;
```
* **Specifiers:** C++ operators
* **Parameters:** Another definition, an item interface or an actor class.
* **Returns:** Whether the stored `Class` equals the compared class. A null item compares equal only when this definition's class is null.
* **Behavior:** Other definition fields—size, icon and stack settings—do not affect equality. `GetTypeHash` hashes `Class`, supporting class-keyed set lookup.

## Lifecycle & Usage Notes

Rotation swaps the configured X/Y dimensions when placement is tested or rendered. A database lookup is class-based and returns the first matching definition; keep definitions unique by item class. For stack placement, the root must match the class and rotation and have room below the configured limit.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [Grid Inventory Quick Start](limen-interaction-quickstart-grid-inventory.md)
* [ULimenGridItemDatabase](limen-interaction-api-ulimen-grid-item-database.md)
* [FGridInventoryCell](limen-interaction-api-fgrid-inventory-cell.md)