# ULimenHintWidget

 | |
 :--- | :--- |
 **Module** | `LimenHints` |
 **Header** | `#include "UMG/LimenHintWidget.h"` |
 **Inherits** | `ULimenWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenHintWidget` is the UMG-facing widget base used to display a hint's title and body. `ULimenHint` creates the configured widget, supplies its text through `SetHintText`, and invokes the inherited widget show/hide operations. The widget stores the text; layout and visual presentation are supplied by the widget implementation and its Blueprint or C++ subclass.

Use this as the configured widget class for a hint. The hint system does not expose title or body setters on the hint widget as Blueprint-callable functions; the text is set through its C++ API.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Title` | `FText` | Empty | `BlueprintReadOnly` | Protected title value updated by `SetHintText`; available to Blueprint as read-only data. |
 `Text` | `FText` | Empty | `BlueprintReadOnly` | Protected body value updated by `SetHintText`; available to Blueprint as read-only data. |

## Functions

### `SetHintText`
```cpp
void SetHintText(const FText& InTitle, const FText& InText);
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `InTitle` — Title to store for display.
  * `InText` — Body text to store for display.
* **Returns:** No value.
* **Behavior:** Copies the arguments into `Title` and `Text`, respectively. It does not show or hide the widget.

## Lifecycle & Usage Notes

The hint creates the widget for the world's first player controller during `ULimenHint::Initialize`; the widget is not created by this class on its own. Subclasses should provide presentation for the protected Blueprint-read-only `Title` and `Text` values. Widget visibility and removal are controlled by the hint through the inherited `ULimenWidget` behavior.

## Related
* [Hint Lifecycle](limen-hints-system-hint-lifecycle.md)
* [Quick Start: Hint Lifecycle](limen-hints-quickstart-hint-lifecycle.md)
* [ULimenHint API](limen-hints-api-u-limen-hint.md)