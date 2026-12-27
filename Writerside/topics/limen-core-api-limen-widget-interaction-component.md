# ULimenWidgetInteractionComponent

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Components/LimenWidgetInteractionComponent.h"` |
| **Inherits** | `UWidgetInteractionComponent` |
| **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

This component subclasses Unreal's widget interaction component without changing its pointer-key behavior. Its only Limen-specific default is to remain inactive until explicitly activated; calls to activation, deactivation, and pointer-key handling are forwarded directly to the superclass.

## Properties

No additional public or protected properties.

## Functions

### `ULimenWidgetInteractionComponent`
```cpp
ULimenWidgetInteractionComponent();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Enables component ticking and disables auto-activation.

### `Activate` / `Deactivate`
```cpp
virtual void Activate(bool bReset = false) override;
virtual void Deactivate() override;
```
* **Specifiers:** C++ overrides.
* **Parameters:** `bReset` is forwarded on activation.
* **Returns:** None.
* **Behavior:** Each only calls the superclass implementation.

### `PressPointerKey`
```cpp
virtual void PressPointerKey(FKey Key) override;
```
* **Specifiers:** C++ override.
* **Parameters:** Key to press.
* **Returns:** None.
* **Behavior:** Forwards the key directly to `UWidgetInteractionComponent::PressPointerKey`.

## Lifecycle & Usage Notes

Because `bAutoActivate` is false, activate the component before expecting widget interaction. No extra pointer routing, filtering, or state is introduced by this subclass.

## Related
* [Input System](limen-core-system-input.md)
* [Quick Start](limen-core-quickstart-input.md)