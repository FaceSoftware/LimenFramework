# ULimenDynamicAudioRangeCompressionSetting

 | |
 :--- | :--- |
 **Module** | `LimenAudioSettings` |
 **Header** | `#include "Settings/LimenDynamicAudioRangeCompressionSetting.h"` |
 **Inherits** | `ULimenSelectionSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenDynamicAudioRangeCompressionSetting` presents two audio-range choices—Normal and Night Mode—and applies the selected choice as a numeric FMOD global parameter value. It is intended to be registered in the audio settings subsystem's configured settings list. The implementation maps the configured Normal selection ID to `0.0` and the Night Mode selection ID to `1.0`; for any other current selection ID, it parses that ID as a float. It depends on the FMOD Studio runtime being available when the setting is applied and does not apply the selection through the parent implementation.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `FMODParameter` | `FName` | `PA_DynamicRangeCompression` | `EditAnywhere`, Category `Dynamic Range Compression` | Name passed to FMOD's global parameter setter. |
| `NormalOptionDisplayId` | `FName` | `0` | `EditAnywhere`, Category `Dynamic Range Compression` | Set by the constructor to the Normal selection ID. When this matches the current selection's ID, the applied FMOD parameter value is `0.0`. |
| `LowOptionDisplayId` | `FName` | `1` | `EditAnywhere`, Category `Dynamic Range Compression` | Set by the constructor to the Night Mode selection ID. When this matches the current selection's ID, the applied FMOD parameter value is `1.0`. |

## Functions

### `ULimenDynamicAudioRangeCompressionSetting`

```cpp
ULimenDynamicAudioRangeCompressionSetting();
```
* **Specifiers:** `C++ constructor`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets the inherited category to **General**, display name to **Audio Range**, description to **Audio range type.**, and FMOD parameter name to `PA_DynamicRangeCompression`. Creates the Normal (`0`) and Night Mode (`1`) selection entries, stores their IDs in the two option-ID members, sets Normal as the default selection, and appends both entries to `PossibleSelections`.

### `ApplySettingImplementation`

```cpp
virtual void ApplySettingImplementation(const bool bUserRequest) override;
```
* **Specifiers:** `C++ only` protected override.
* **Parameters:** `bUserRequest` — indicates whether the apply originated from a user request; this implementation does not inspect it.
* **Returns:** None.
* **Behavior:** Looks up the `FMODStudio` module and its runtime Studio system. If either is unavailable, returns without changing the FMOD parameter. Otherwise compares `GetCurrentValue().Id` with `LowOptionDisplayId` and `NormalOptionDisplayId`, producing `1.0` for Night Mode and `0.0` for Normal; any other ID is converted with `FCString::Atof`. It calls `UFMODBlueprintStatics::SetGlobalParameterByName(FMODParameter, ParameterValue)`. The parent apply implementation is not called.

## Lifecycle & Usage Notes

The constructor supplies the choices and default; the inherited selection-setting workflow determines when `ApplySettingImplementation` runs. The FMOD runtime must be available at apply time, or the method returns without applying anything. The configured Normal and Night Mode IDs are explicitly mapped; any other selection ID is expected to represent a numeric value because the implementation parses it as a float.

## Related
* [Dynamic Range Compression](limen-audio-settings-system-dynamic-range-compression.md)
* [Quick Start](limen-audio-settings-quickstart-dynamic-range-compression.md)
* [Module Overview](limen-audio-settings-overview.md)