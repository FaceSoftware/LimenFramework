# FLimenFMODStepAudioData

 | |
 :--- | :--- |
 **Module** | `LimenFMOD` |
 **Header** | `#include "Components/LimenFMODStepAudioComponent.h"` |
 **Inherits** | None (plain C++ struct with Unreal reflection) |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FLimenFMODStepAudioData` is one entry in a footstep component's physical-material-to-event map. The material identifies the surface, and `StepsAudio` supplies the FMOD event to play when the component finds that material under its owner's character movement component.

Entries are stored in a `TSet`. Equality and hashing both use `PhysicalMaterial`, making the material the lookup key: entries for the same material compare equal even if their event pointers differ. Use this struct to configure mappings through the owning component's `SoundSettingsList`; the struct does not perform lookup or playback itself.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `PhysicalMaterial` | `TSoftObjectPtr<UPhysicalMaterial>` | Empty soft pointer | `EditAnywhere, Category="Limen"` | Surface key used when the component looks up the current floor material. Equality and the hash function are based on this member. |
 `StepsAudio` | `TObjectPtr<UFMODEvent>` | `nullptr` | `EditAnywhere, Category="Limen"` | FMOD event selected for a matching physical material. The component returns this event from its lookup; playback is initiated by the component. |

## Functions

### `operator==`
```cpp
bool operator==(const FLimenFMODStepAudioData& Other) const;
```
* **Specifiers:** C++ only.
* **Parameters:** `Other` — Another footstep mapping entry.
* **Returns:** `true` when both entries' `PhysicalMaterial` values compare equal; otherwise `false`.
* **Behavior:** Compares only the physical-material soft object pointers. `StepsAudio` is not part of equality.

### `GetTypeHash`
```cpp
[[nodiscard]] static UE_FORCEINLINE_HINT uint32 GetTypeHash(const FLimenFMODStepAudioData& Data);
```
* **Specifiers:** Header-defined static inline free function; not a struct member or reflected function.
* **Parameters:** `Data` — The entry to hash.
* **Returns:** The pointer-type hash returned by `Data.PhysicalMaterial.GetPtrTypeHash()`.
* **Behavior:** Hashes by the same physical-material key used by `operator==`, allowing the struct to be used as a `TSet` element.

## Lifecycle & Usage Notes

- This is a configuration value rather than a UObject; it does not own an event instance or have a runtime lifecycle of its own.
- `PhysicalMaterial` is a soft object pointer, while `StepsAudio` is a `TObjectPtr`. Runtime event selection is performed by [`ULimenFMODStepAudioComponent`](limen-fmod-api-ulimen-fmod-step-audio-component.md).
- A material key is unique within the component's `TSet` according to the physical-material equality and hash functions. The implementation can also look up a null material key if one is configured.
- The struct declares no delegates or events.

## Related
* [Footstep Audio](limen-fmod-system-footstep-audio.md)
* [Quick Start: Footstep Audio](limen-fmod-quickstart-footstep-audio.md)
* [`ULimenFMODStepAudioComponent`](limen-fmod-api-ulimen-fmod-step-audio-component.md)