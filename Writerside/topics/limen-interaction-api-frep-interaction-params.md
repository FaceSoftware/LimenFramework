# FRepInteractionParams

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/Interaction/LimenInteractionComponent.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FRepInteractionParams` carries the controller and pawn context associated with an interaction request. `ULimenInteractionComponent` stores it as replicated state and supplies the same pair to interactable notifications on the server and clients. The structure does not validate that the controller possesses the pawn; it captures the pointers provided by its caller.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Controller` | `TObjectPtr<AController>` | Null-initialized by default construction | `UPROPERTY()` | Controller that initiated or owns the interaction. |
 `Pawn` | `TObjectPtr<APawn>` | Null-initialized by default construction | `UPROPERTY()` | Pawn associated with the interaction. |

## Functions

### `FRepInteractionParams()`
```cpp
FRepInteractionParams() = default;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A default-initialized value.
* **Behavior:** Leaves both object pointers default initialized.

### `FRepInteractionParams(AController* InController)`
```cpp
explicit FRepInteractionParams(AController* InController);
```
* **Specifiers:** C++ only
* **Parameters:** `InController` — May be null.
* **Returns:** A parameter value.
* **Behavior:** Stores the controller and, when non-null, captures `InController->GetPawn()`; otherwise `Pawn` is null.

### `FRepInteractionParams(APawn* InPawn)`
```cpp
explicit FRepInteractionParams(APawn* InPawn);
```
* **Specifiers:** C++ only
* **Parameters:** `InPawn` — May be null.
* **Returns:** A parameter value.
* **Behavior:** Stores the pawn and, when non-null, captures `InPawn->GetController()`; otherwise `Controller` is null.

### `FRepInteractionParams(AController* InController, APawn* InPawn)`
```cpp
FRepInteractionParams(AController* InController, APawn* InPawn);
```
* **Specifiers:** C++ only
* **Parameters:** `InController`, `InPawn` — Stored as supplied, including null values.
* **Returns:** A parameter value.
* **Behavior:** Does not derive either pointer from the other or perform consistency checks.

## Lifecycle & Usage Notes

The interaction component replicates this structure to the owning client. `SetupInteractionParams` only updates it when the component owner has authority. Treat the stored UObject references as runtime context, not durable identifiers.

## Related
* [Interaction Detection](limen-interaction-system-interaction-detection.md)
* [ULimenInteractionComponent](limen-interaction-api-ulimen-interaction-component.md)