# ALimenInputListener

 | |
 :--- | :--- |
 **Module** | `LimenKeyBindSettings` |
 **Header** | `#include "AsyncActions/LimenAsyncActionKeyRebind.h"` |
 **Inherits** | `ALimenGameplayManager` |
 **Reflection** | `UCLASS(NotBlueprintType, NotBlueprintable)` |

## Purpose & Role

`ALimenInputListener` is a short-lived actor used by [`ULimenAsyncActionKeyRebind`](limen-key-bind-settings-api-ulimen-async-action-key-rebind.md) to receive a replacement key. It enables the supplied player's input component and binds one `AnyKey` pressed handler; it does not decide which mapping to change or how the key should be saved.

The class is not Blueprintable or BlueprintType and is not declared with the module export macro. The async rebind action owns its spawn and destruction lifecycle.

## Properties

This class declares no public or protected properties.

## Functions

### `EnableInput`
```cpp
virtual void EnableInput(APlayerController* PlayerController) override;
```
* **Specifiers:** `AActor` override
* **Parameters:** `PlayerController` — The controller that provides the input component; the implementation expects it to be usable by the parent `EnableInput` call.
* **Returns:** Nothing.
* **Behavior:** Calls the parent implementation, checks that `InputComponent` exists, then binds `EKeys::AnyKey` on `IE_Pressed` to `KeyPressed`. The binding is marked to execute when paused.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnKeyPressed` | `FKeyPressedDelegate(FKey PressedKey)` | This is a native, non-dynamic delegate executed by `KeyPressed` when it is bound and the input component receives an `AnyKey` press. |

## Lifecycle & Usage Notes

The rebind action spawns this actor in the controller's world, enables its input, binds `OnKeyPressed`, and destroys it during cleanup. `KeyPressed` checks `IsBound()` before executing the delegate. The input binding runs while paused, independently of whether the action's timeout tick advances while paused.

## Related
* [Key Rebinding System](limen-key-bind-settings-system-key-rebinding.md)
* [Key Rebinding Quick Start](limen-key-bind-settings-quickstart-key-rebinding.md)
* [`ULimenAsyncActionKeyRebind` API Reference](limen-key-bind-settings-api-ulimen-async-action-key-rebind.md)