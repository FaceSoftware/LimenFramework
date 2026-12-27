# ALimenFMODAmbientSound

 | |
 :--- | :--- |
 **Module** | `LimenFMOD` |
 **Header** | `#include "Components/LimenFMODAudioComponent.h"` |
 **Inherits** | `AFMODAmbientSound` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenFMODAmbientSound` is an FMOD ambient sound actor whose default FMOD audio component is replaced with `ULimenFMODAudioComponent`. Use it for ambient FMOD events that should participate in Limen game-mode pause notifications without manually replacing the actor's component.

The actor does not add its own playback logic, properties, or pause-state subscription. Pause behavior and its authority/game-mode requirements belong to the replacement component.

## Properties

This actor declares no properties of its own.

## Functions

### `ALimenFMODAmbientSound`
```cpp
explicit ALimenFMODAmbientSound(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** `ObjectInitializer` — Unreal object initializer, defaulting to `FObjectInitializer::Get()`.
* **Returns:** Nothing.
* **Behavior:** Calls the base constructor with the object initializer configured to use `ULimenFMODAudioComponent` as the default subobject class for the component named `FMODAudioComponent0`. It adds no additional constructor behavior.

## Lifecycle & Usage Notes

- Construct or place the actor as an ambient sound actor; its component replacement is performed during object construction through `FObjectInitializer`.
- The component it installs defaults to world-pause handling enabled and automatic activation disabled. See the [component API reference](limen-fmod-api-ulimen-fmod-audio-component.md) for binding and activation behavior.
- The actor declares no delegates or events of its own.

## Related
* [Pause-Aware Audio](limen-fmod-system-pause-aware-audio.md)
* [Quick Start: Pause-Aware Audio](limen-fmod-quickstart-pause-aware-audio.md)
* [`ULimenFMODAudioComponent`](limen-fmod-api-ulimen-fmod-audio-component.md)