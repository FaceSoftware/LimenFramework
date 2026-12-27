# ULimenInteractablePromptComponent

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/Interactable/LimenInteractablePromptComponent.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

This lightweight actor component stores the user-facing prompt associated with an interaction target and exposes a change notification for UI or other presentation code. It does not find interactables or display a widget itself; attach it to the relevant actor and read or subscribe to its prompt value.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnPromptChanged` | `FInteractablePrompt` | Empty multicast delegate | `UPROPERTY(BlueprintAssignable)` | Dynamic multicast event carrying the new prompt. |
 `InteractionPrompt` | `FText` | Default-constructed empty text | `UPROPERTY(EditAnywhere, BlueprintReadOnly)` | Prompt text currently returned to consumers. |

## Functions

### `ULimenInteractablePromptComponent`
```cpp
ULimenInteractablePromptComponent();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** A non-ticking prompt component.
* **Behavior:** Disables component ticking.

### `GetPromptText`
```cpp
const FText& GetPromptText() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A const reference to `InteractionPrompt`.
* **Behavior:** Reads the currently configured prompt without broadcasting.

### `SetPromptText`
```cpp
UFUNCTION(BlueprintCallable)
void SetPromptText(const FText& NewPrompt);
```
* **Specifiers:** BlueprintCallable
* **Parameters:** `NewPrompt` — New text value; empty text is accepted.
* **Returns:** Nothing.
* **Behavior:** Assigns the prompt and broadcasts `OnPromptChanged` every time it is called, including when the value equals the previous text.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnPromptChanged` | `FInteractablePrompt(const FText& Prompt)` | Immediately after `SetPromptText` assigns the new text. |

## Lifecycle & Usage Notes

The component has no tick, replication or automatic UI behavior in its implementation. Bind listeners before changing the prompt if the initial assignment must be observed; `GetPromptText()` does not emit an event.

## Related
* [Interactables](limen-interaction-system-interactables.md)
* [Interactables Quick Start](limen-interaction-quickstart-interactables.md)
* [ULimenInteractableComponent](limen-interaction-api-ulimen-interactable-component.md)