# ULimenBTService_SetFocus

| | |
| :--- | :--- |
| **Module** | `LimenAI` |
| **Header** | `#include "BTService/LimenBTService_SetFocus.h"` |
| **Inherits** | `UBTService_DefaultFocus` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

This class specializes Unreal's default Behavior Tree focus service for gameplay focus. The inherited node selects a target from its configured blackboard key while its branch is active; this subclass changes its displayed node name and focus priority, leaving target resolution and focus lifecycle to `UBTService_DefaultFocus`.

## Functions

### `ULimenBTService_SetFocus`

```cpp
explicit ULimenBTService_SetFocus(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** `explicit`, `C++ only`
* **Parameters:**
  * `ObjectInitializer` — Unreal object initializer forwarded to the base service; defaults to `FObjectInitializer::Get()`.
* **Returns:** Nothing.
* **Behavior:** Initializes the base service with the supplied object initializer, sets `FocusPriority` to `EAIFocusPriority::Gameplay`, and sets the Behavior Tree node name to `Set gameplay focus`.

## Lifecycle & Usage Notes

Add the service to the relevant Behavior Tree branch and configure the inherited blackboard key. The engine's default-focus service applies and releases focus as the branch becomes relevant or ceases to be relevant. `Gameplay` priority is higher than the engine's `Move` and `Default` focus priorities, so this target can take precedence over movement focus.

## Related

* [Movement & Targeting](limen-ai-system-movement-and-targeting.md)
* [Quick Start: Movement & Targeting](limen-ai-quickstart-movement-and-targeting.md)