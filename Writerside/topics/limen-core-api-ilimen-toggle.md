# ILimenToggle

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Interfaces/LimenToggle.h"` |
| **Inherits** | Plain Unreal interface type |
| **Reflection** | C++ interface paired with `ULimenToggle` |

## Purpose & Role

`ILimenToggle` describes an object that can be turned on or off by a controller and instigating pawn. It is a behavior boundary for traps and interactive devices; it does not store whether the object is currently on and does not impose authority, replication, or idempotency policy.

## Properties

No properties.

## Functions

### `TurnOn`
```cpp
UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
void TurnOn(AController* Controller, APawn* Instigator);
```
* **Specifiers:** `BlueprintCallable`, `BlueprintImplementableEvent`.
* **Parameters:** `Controller` identifies the responsible controller, optional; `Instigator` identifies the triggering pawn, optional.
* **Returns:** None.
* **Behavior:** Calls the implementing Blueprint/C++ behavior. No native implementation or null validation is supplied.

### `TurnOff`
```cpp
UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
void TurnOff(AController* Controller, APawn* Instigator);
```
* **Specifiers:** `BlueprintCallable`, `BlueprintImplementableEvent`.
* **Parameters:** Responsible controller and triggering pawn; either may be null by convention.
* **Returns:** None.
* **Behavior:** Calls the implementer's off behavior. The interface does not ensure `TurnOn` was previously called.

## Lifecycle & Usage Notes

The reflection wrapper is [`ULimenToggle`](limen-core-api-ulimen-toggle.md). Implementers own state, access checks, replication, and repeated-call behavior.

## Related
* [Actor Interfaces](limen-core-system-actor-interfaces.md)
* [Quick Start](limen-core-quickstart-actor-interfaces.md)
* [`ULimenToggle`](limen-core-api-ulimen-toggle.md)