# ULimenGridCellWidget

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Widgets/LimenGridInventoryEntryWidget.h"` |
 **Inherits** | `ULimenWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenGridCellWidget` is the UMG base displayed inside one cell of `SLimenGridInventory`. It stores the current placement-highlight case and notifies a Blueprint-native event when that value changes. The Slate parent creates it with a world context and uses it to show valid, invalid or cleared placement feedback.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `CurrentHighlightCase` | `EGridCellHighlightCase` | `EGridCellHighlightCase::None` | `UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess=true))` | Current placement visual state, readable from Blueprint despite being private in C++. |

## Functions

### `SetPlacementHighlightCase`
```cpp
virtual void SetPlacementHighlightCase(EGridCellHighlightCase NewCase);
```
* **Specifiers:** C++ virtual
* **Parameters:** `NewCase` — New highlight state; any declared enum value is accepted.
* **Returns:** Nothing.
* **Behavior:** Assigns `CurrentHighlightCase` and invokes `PlacementHighlightCaseChanged(NewCase)`; it does not suppress notifications when the value is unchanged.

### `PlacementHighlightCaseChanged`
```cpp
UFUNCTION(BlueprintNativeEvent)
void PlacementHighlightCaseChanged(EGridCellHighlightCase NewCase);
virtual void PlacementHighlightCaseChanged_Implementation(EGridCellHighlightCase NewCase);
```
* **Specifiers:** Protected BlueprintNativeEvent and native implementation
* **Parameters:** `NewCase` — Value just stored by the setter.
* **Returns:** Nothing.
* **Behavior:** The native `_Implementation` is empty. Blueprint or C++ subclasses provide the visual response.

## Lifecycle & Usage Notes

The widget does not itself detect placement. `SLimenGridInventory` calls the cell's setter for each preview cell and resets it to `None` when clearing highlights.

## Related
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [Grid Inventory Quick Start](limen-interaction-quickstart-grid-inventory.md)
* [EGridCellHighlightCase](limen-interaction-api-egrid-cell-highlight-case.md)
* [SLimenGridCell](limen-interaction-api-slimen-grid-cell.md)