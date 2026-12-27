# FLimenLevelSequenceTriggered

 | |
 :--- | :--- |
 **Module** | `LimenCinematics` |
 **Header** | `#include "Actors/LimenLevelSequenceTrigger.h"` |
 **Inherits** | N/A — dynamic multicast delegate type |
 **Reflection** | `DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam` |

## Purpose & Role

`FLimenLevelSequenceTriggered` is the dynamic multicast event type exposed by `ALimenLevelSequenceTrigger`. It carries the actor that activated the trigger so native listeners and Blueprint event bindings can respond without modifying or subclassing the trigger's sequence-loading code.

The delegate is declared in the trigger's public header and is exposed by the trigger's `OnTriggered` property as `BlueprintAssignable`. The trigger broadcasts it after an overlap passes its eligibility checks, a valid sequence player/actor is available, and playback is started.

## Properties

This delegate type has no properties of its own. It is stored as the `OnTriggered` property on [`ALimenLevelSequenceTrigger`](limen-cinematics-api-a-limen-level-sequence-trigger.md).

## Functions

### Delegate signature

```cpp
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLimenLevelSequenceTriggered, AActor*, TriggeringActor);
```
* **Specifiers:** Dynamic multicast delegate declaration; the consuming property is `UPROPERTY(BlueprintAssignable)`.
* **Parameters:** `TriggeringActor` — Actor accepted by the trigger's overlap callback. The callback rejects a null actor before broadcasting.
* **Returns:** No return value.
* **Behavior:** Listeners receive the accepted overlapping actor. In `ALimenLevelSequenceTrigger::TriggerBoxBeginOverlap`, broadcast occurs after the trigger is marked as fired and `PlaySequence` is called.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `FLimenLevelSequenceTriggered` | `void(AActor* TriggeringActor)` | When `ALimenLevelSequenceTrigger` accepts an overlap and has a loaded sequence ready for playback. The event is exposed as `OnTriggered` on the actor. |

## Lifecycle & Usage Notes

- Bind to the trigger actor's `OnTriggered` property; the delegate type itself does not own listeners or playback state.
- Because it is a dynamic multicast delegate, it can be bound from Blueprint through the actor's assignable event property as well as through supported Unreal dynamic-delegate binding in C++.
- No event is broadcast for a disabled trigger, a rejected actor class, a tearing-down world, or an overlap for which sequence loading fails.

## Related
* [Level Sequence Trigger](limen-cinematics-system-level-sequence-trigger.md)
* [ALimenLevelSequenceTrigger API](limen-cinematics-api-a-limen-level-sequence-trigger.md)