# ELimenDoorState

| | |
| :--- | :--- |
| **Module** | `LimenDoors` |
| **Header** | `#include "Doors/LimenDoorBase.h"` |
| **Inherits** | Scoped enum with underlying type `uint8` |
| **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

`ELimenDoorState` describes the settled and transitional states tracked by `ALimenDoorBase`. C++ callers can inspect it with `GetDoorState`; Blueprint and C++ door implementations can use the values when coordinating animation and interaction. The state belongs to the door actor, not to the lock component.

## Values

| Value | Description |
| :--- | :--- |
| `Undefined` | Hidden sentinel used before the door is initialized to open or closed. The constructor assigns this state; `BeginPlay` normally replaces it with a settled state. |
| `Open` | The door is fully open. |
| `Closed` | The door is fully closed. |
| `Opening` | Opening has been requested and its animation is in progress. |
| `OpenFailed` | Declared state for an open-failure animation. The current base implementation does not assign it. |
| `Closing` | Closing has been requested and its animation is in progress. |
| `CloseFailed` | Declared state for a close-failure animation. The current base implementation does not assign it. |
| `MAX` | Hidden maximum/index sentinel. |

## Lifecycle & Usage Notes

`ALimenDoorBase::BeginPlay` sets the initial settled state through an immediate open or close operation. Animated operations enter `Opening` or `Closing`; the animation implementation should call `NotifyAnimationFinished` to commit `Open` or `Closed`. Check equality against the specific state needed rather than treating every non-open state as closed, since transitions and `Undefined` are distinct.

## Related
* [Door State System](limen-doors-system-door-state.md)
* [Door State Quick Start](limen-doors-quickstart-door-state.md)
* [`ALimenDoorBase` API](limen-doors-api-alimen-door-base.md)