# ALimenHintTrigger

 | |
 :--- | :--- |
 **Module** | `LimenHints` |
 **Header** | `#include "Triggers/LimenHintTrigger.h"` |
 **Inherits** | `ALimenTrigger` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenHintTrigger` is a level-placeable trigger that owns one hint and enables it when a player-controlled pawn overlaps the trigger. It loads the configured hint and widget classes at runtime, creates the hint with the trigger as its outer, and keeps a strong reference for the trigger's play lifetime.

Use it for a single overlap-driven hint. The hint instance is not registered with `ALimenHintsManager`; managed hints and trigger-owned hints have independent lifetimes and enable paths.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `HintClass` | `TSoftClassPtr<ULimenHint>` | Unset | `EditAnywhere` | Soft class loaded and instantiated as this trigger's hint during `BeginPlay`. |
 `HintWidgetClass` | `TSoftClassPtr<ULimenHintWidget>` | Unset | `EditAnywhere` | Soft widget class loaded and assigned to the hint before it is initialized. |
 `HintInstance` | `TStrongObjectPtr<ULimenHint>` | Empty | C++ member (private) | Strong reference to the hint created for this trigger. Reset during `EndPlay`. |

## Functions

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** `C++ only`, override
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Calls the superclass implementation and synchronously loads `HintClass`. If the class cannot be loaded or is abstract, logs a `LogTemp` warning and returns without creating a hint. Otherwise it creates the hint with this trigger as its outer; if the instance is valid, it synchronously loads and assigns `HintWidgetClass` and calls the hint's `Initialize` method.

### `EndPlay`
```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** `C++ only`, override
* **Parameters:**
  * `EndPlayReason` — End-play reason forwarded to `ALimenTrigger::EndPlay`.
* **Returns:** No value.
* **Behavior:** Calls the superclass implementation, asks a valid hint to `ReleaseWidget`, and resets the trigger's strong reference.

### `ComponentBeginOverlap`
```cpp
virtual void ComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                   UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                   const FHitResult& SweepResult) override;
```
* **Specifiers:** `C++ only`, protected override
* **Parameters:**
  * `OverlappedComponent`, `OtherComp`, `OtherBodyIndex`, `bFromSweep`, `SweepResult` — Overlap callback data; this implementation does not inspect these values.
  * `OtherActor` — Must be a player-controlled and locally controlled `APawn` for the hint to be enabled.
* **Returns:** No value.
* **Behavior:** Ignores overlaps from non-pawns, non-player-controlled pawns, and player pawns that are not locally controlled. If the other actor is eligible and the hint instance is valid, enables the hint. The implementation does not call the superclass overlap handler.

### `GetHintInstance`
```cpp
template<typename T = ULimenHint>
T* GetHintInstance() const;
```
* **Specifiers:** `C++ only`; protected inline template
* **Parameters:** None. `T` defaults to `ULimenHint` and can be a derived hint class.
* **Returns:** The stored hint as `T*`, or `nullptr` if there is no instance or it cannot be cast to `T`.
* **Behavior:** With the default `T` (`ULimenHint`), returns the strong pointer's object. For a derived `T`, casts the instance and returns the result; a failed cast yields `nullptr`.

## Lifecycle & Usage Notes

Assign both soft class properties in the level or actor defaults before play begins. `BeginPlay` performs synchronous loads and initializes the hint; a missing or abstract hint class produces a warning and prevents instance creation. A missing widget class means `ULimenHint::Initialize` cannot create a widget. Unlike the manager, the trigger has no separate explicit initialization method. Only locally controlled, player-controlled pawns activate the hint. The overlap callback's parameters other than `OtherActor` are ignored, and the base overlap callback is not invoked.

## Related
* [Hint Triggers](limen-hints-system-hint-triggers.md)
* [Quick Start: Hint Triggers](limen-hints-quickstart-hint-triggers.md)
* [ULimenHint API](limen-hints-api-u-limen-hint.md)