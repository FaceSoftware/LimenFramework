# ULimenCenteredScrollBox

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenCenteredScrollBox.h"` |
 **Inherits** | `UWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenCenteredScrollBox` is a minimal `UWidget` wrapper that creates an empty Slate `SScrollBox`. It currently has no UMG slot API or custom centering logic, so content management and horizontal centering are not provided by this class.

## Properties

This class declares no properties.

## Functions

### `RebuildWidget`
```cpp
virtual TSharedRef<SWidget> RebuildWidget() override;
```
* **Specifiers:** Protected UMG override
* **Behavior:** Returns a newly constructed `SScrollBox` with no children or additional configuration.

## Lifecycle & Usage Notes

The matching implementation creates an empty scroll box, but this class does not expose a panel-slot API for adding UMG children. It does not configure alignment or other scroll behavior.

## Related
* [Display Widgets](limen-widgets-system-display-widgets.md)
* [Module Overview](limen-widgets-overview.md)