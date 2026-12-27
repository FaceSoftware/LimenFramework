# ULimenChoiceWidget

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Widgets/LimenChoiceWidget.h"` |
 **Inherits** | `ULimenWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenChoiceWidget` is a `ULimenWidget` base for choice screens. It accepts a prompt plus choice records, forwards that data to a Blueprint implementation for display, and broadcasts the selected record when Blueprint logic calls `MakeChoice`. It deliberately leaves the visual layout and choice interaction to the Blueprint event graph.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnChoiceSelected` | `FChoiceDelegate` | — | `BlueprintAssignable` | Dynamic multicast event carrying the chosen `FGameplayChoiceData`. |

## Functions

### `SetChoicesData`
```cpp
void SetChoicesData(const FGameplayChoiceScreenData& ChoiceData);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** Prompt and choice array to forward to the UI.
* **Behavior:** Calls `ChoiceDataReceived` with the supplied struct; it does not retain or validate it in C++.

### `MakeChoice`
```cpp
void MakeChoice(const FGameplayChoiceData& ChoiceData);
```
* **Specifiers:** Protected `UFUNCTION(BlueprintCallable)`
* **Parameters:** Selected choice record.
* **Behavior:** Broadcasts `OnChoiceSelected` with the provided record; no membership check is performed.

### `ChoiceDataReceived`
```cpp
UFUNCTION(BlueprintImplementableEvent)
void ChoiceDataReceived(const FGameplayChoiceScreenData& ChoiceData);
```
* **Specifiers:** Protected Blueprint-implementable event
* **Behavior:** Invoked by `SetChoicesData`; implementation supplies the screen's presentation and interaction.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnChoiceSelected` | `FChoiceDelegate(const FGameplayChoiceData& ChoiceData)` | When Blueprint/C++ calls `MakeChoice`; `SetChoicesData` alone does not broadcast. |

## Lifecycle & Usage Notes

The class inherits show/hide and optional animation behavior from `ULimenWidget`. Implement `ChoiceDataReceived` in a Blueprint subclass and call `MakeChoice` from the selected option's event path.

## Related
* [Choice and Code Entry](limen-widgets-system-choice-and-code-entry.md)
* [Quick Start: Choice and Code Entry](limen-widgets-quickstart-choice-and-code-entry.md)
* [FGameplayChoiceData](limen-widgets-api-fgameplay-choice-data.md)
* [FGameplayChoiceScreenData](limen-widgets-api-fgameplay-choice-screen-data.md)