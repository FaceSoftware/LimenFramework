# ULimenCommandComponent

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Components/LimenCommandComponent.h"` |
| **Inherits** | `UActorComponent` |
| **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

This component is a lightweight command-broadcast bus for an actor. A caller submits an `FName` command, an array of `FName` arguments, and a requestor UObject; listeners bind to the multicast delegate and decide how to handle it. It does not look up or execute command handlers itself.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnCommandRequested` | `FCommandRequest` | No listeners | `BlueprintAssignable` | Broadcast carries command name, arguments, and requestor. |

## Functions

### `ULimenCommandComponent`
```cpp
ULimenCommandComponent();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Enables component ticking and auto-activates the component; no tick implementation performs command dispatch.

### `ExecuteCommand`
```cpp
UFUNCTION(BlueprintCallable)
void ExecuteCommand(const FName& Command, const TArray<FName>& Args, UObject* Requestor);
void ExecuteCommand(const FName& Command, const FName& Arg, UObject* Requestor);
```
* **Specifiers:** Array overload is `BlueprintCallable`; one-argument overload is C++ only.
* **Parameters:** `Command` is the event name; `Args` contains command arguments (or `Arg` is wrapped into a one-item array); `Requestor` is forwarded unchanged.
* **Returns:** None.
* **Behavior:** Broadcasts `OnCommandRequested` only when the component is active. The single-argument overload creates an array then calls the primary overload. No handler lookup, argument validation, or requestor validity check is done.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnCommandRequested` | `FCommandRequest(Command, Args, Requestor)` | `ExecuteCommand` is called while the component is active. |

## Lifecycle & Usage Notes

The component is active by default, but deactivation suppresses broadcasts; reactivate it to resume dispatch. The component currently enables ticking without defining a tick handler.

## Related
* [Command System](limen-core-system-command.md)
* [Quick Start](limen-core-quickstart-command.md)