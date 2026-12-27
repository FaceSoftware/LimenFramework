# ULimenCharacterMovementAudioData

 | |
 :--- | :--- |
 **Module** | `LimenLocomotion` |
 **Header** | `#include "DataAssets/LimenCharacterMovementAudioData.h"` |
 **Inherits** | `UDataAsset` |
 **Reflection** | `UCLASS(Blueprintable)` |

## Purpose & Role

`ULimenCharacterMovementAudioData` is an editor-configurable data asset associating one physical material with the sound and attenuation used for footsteps on that surface. `ULimenStepAudioComponent` iterates its configured soft references, loads entries synchronously, compares `PhysicalMaterial` against the ground trace result, and uses `StepsAudio` for playback. The attenuation's falloff distance also sets the maximum distance for the associated AI hearing noise event.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `PhysicalMaterial` | `TSoftObjectPtr<UPhysicalMaterial>` | Unset | `EditAnywhere, Category="Limen"` | Surface asset matched by pointer equality against the physical material from the component's ground trace. |
| `StepsAudio` | `TSoftObjectPtr<USoundBase>` | Unset | `EditAnywhere, Category="Limen"` | Sound synchronously loaded and played for matching footsteps. |
| `Attenuation` | `TSoftObjectPtr<USoundAttenuation>` | Unset | `EditAnywhere, Category="Limen"` | Footstep attenuation asset; when loaded and available, its falloff distance bounds the AI noise event. |

## Lifecycle & Usage Notes

Create an asset instance, assign the physical material and sound, optionally set attenuation, then add its soft reference to `ULimenStepAudioComponent::SoundSettingsList`. The component loads matching entries synchronously when resolving a surface; keep the referenced assets available to the project and avoid null/unassigned entries.

## Related
* [Step Audio System](limen-locomotion-system-step-audio.md)
* [Step Audio Quick Start](limen-locomotion-quickstart-step-audio.md)
* [Step Audio Component](limen-locomotion-api-ulimen-step-audio-component.md)