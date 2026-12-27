# FHintDelegate

 | |
 :--- | :--- |
 **Module** | `LimenHints` |
 **Header** | `#include "Objects/LimenHint.h"` |
 **Inherits** | None (native multicast delegate type) |
 **Reflection** | Plain C++ (`DECLARE_MULTICAST_DELEGATE`) |

## Purpose & Role

`FHintDelegate` is the native, parameterless multicast delegate type used for a hint's `OnHintDismissed` event. C++ listeners can subscribe to be notified when the hint's widget was showing and the hint hides or removes it. It is not a dynamic/Blueprint delegate.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `FHintDelegate` | `FHintDelegate()` | The delegate type itself does not broadcast. A `ULimenHint` broadcasts its `OnHintDismissed` instance only when its internal hide operation detects that the widget was showing. |

## Lifecycle & Usage Notes

Subscribe to the `OnHintDismissed` member on a hint instance and retain the returned handle if the listener must later be removed. The delegate has no parameters and is not Blueprint assignable.

```cpp
const FDelegateHandle Handle = Hint->OnHintDismissed.AddLambda([]() {});
Hint->OnHintDismissed.Remove(Handle);
```

## Related
* [Hint Lifecycle](limen-hints-system-hint-lifecycle.md)
* [Quick Start: Hint Lifecycle](limen-hints-quickstart-hint-lifecycle.md)
* [ULimenHint API](limen-hints-api-u-limen-hint.md)