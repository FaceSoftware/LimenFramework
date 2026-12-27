# Dynamic Range Compression

 | |
 :--- | :--- |
 **Module** | `LimenAudioSettings` |
 **Entry Point** | `ULimenDynamicAudioRangeCompressionSetting` |
 **Dependencies** | `LimenModularSettings` (public); `FMODStudio` (private) |

## Overview & Problem Solved

Players who listen at low volume often want loud and quiet sounds to be closer together. This setting offers **Normal** and **Night Mode** and writes the choice to an FMOD global parameter. The module does no audio processing. Your FMOD Studio project decides what the parameter changes, for example the amount of compression on a bus.

For a continuous level, use [Volume Levels](limen-audio-settings-system-volume-levels.md) instead.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenDynamicAudioRangeCompressionSetting`](limen-audio-settings-api-ulimen-dynamic-audio-range-compression-setting.md) | Defines the two choices and writes the current one to FMOD. |
 `ULimenSelectionSetting` | External base class that stores the list of choices and the selected one. |
 `UFMODBlueprintStatics` | FMOD integration library used to set the global parameter by name. |

### Choices

| Display name | Selection ID | Value sent to FMOD | Description text |
| :--- | :--- | :--- | :--- |
| Normal (default) | `0` | `0.0` | Normal audio range. |
| Night Mode | `1` | `1.0` | Low audio range between loud and silent sounds. |

### Configuration

| Property | Type | Default | Effect |
| :--- | :--- | :--- | :--- |
| `FMODParameter` | `FName` | `PA_DynamicRangeCompression` | Global parameter that receives the value. |
| `NormalOptionDisplayId` | `FName` | `0` | The selection with this ID sends `0.0`. |
| `LowOptionDisplayId` | `FName` | `1` | The selection with this ID sends `1.0`. |

All three are `protected` and `EditAnywhere`.

The constructor also sets `Category` to `General`, `DisplayName` to `Audio Range`, and `Description` to `Audio range type.`. It does not set `DevelopmentName`.

<!-- TODO: verify the inherited DevelopmentName default, and whether it is safe to use as a save key when the class is listed without a child class -->

## Lifecycle & Data Flow

1. **Initialization:** The constructor builds the two entries, stores their IDs in `NormalOptionDisplayId` and `LowOptionDisplayId`, adds the entries to `PossibleSelections`, and sets `DefaultSelectionId` to `0`.
2. **Selection:** The base class changes the current choice.
3. **Apply (`ApplySettingImplementation`):**
    1. Looks up the loaded `FMODStudio` module.
    2. Returns if the module or its runtime Studio system is not available.
    3. Picks the value from the current selection ID, checking in this order: `1.0` if it equals `LowOptionDisplayId`, `0.0` if it equals `NormalOptionDisplayId`, and otherwise the ID parsed with `FCString::Atof`.
    4. Calls `UFMODBlueprintStatics::SetGlobalParameterByName(FMODParameter, Value)`.
4. **Teardown:** The parameter is not reset.

The `bUserRequest` argument has no effect. The override does not call the base `ApplySettingImplementation`, and the class has no FMOD state to cache.

<!-- TODO: verify when the base class applies the setting after loading saved data -->

## Decoupling & Extension Points

* **Different parameter:** Set `FMODParameter` in a child class constructor.
* **Renamed IDs:** A child class can give the two entries non-numeric IDs. Set `NormalOptionDisplayId`, `LowOptionDisplayId`, and `DefaultSelectionId` to match.
* **More choices:** A child class can add entries to `PossibleSelections`. The ID of each added entry must be a numeric string, because it is parsed into the value sent to FMOD.
* **Other behavior:** Override `ApplySettingImplementation()` and call the parent version to keep the FMOD write.

## Limitations & Edge Cases

* A selection ID that matches neither option-ID member and is not numeric is sent as `0.0`.
* If both option-ID members hold the same ID, that selection sends `1.0`.
* The setting does not check that the parameter exists, and it ignores the outcome of the write.
* If the FMOD runtime is unavailable, the write is dropped and not retried. The choice itself is kept, so applying again later sends it.
* The parameter must be global. A parameter local to an event is not reached by this call.
* There is no Unreal audio equivalent. Sounds played outside FMOD are not affected.

## Related
* [Quick Start: Dynamic Range Compression](limen-audio-settings-quickstart-dynamic-range-compression.md)
* [`ULimenDynamicAudioRangeCompressionSetting` API Reference](limen-audio-settings-api-ulimen-dynamic-audio-range-compression-setting.md)
* [Audio Settings Subsystem](limen-audio-settings-system-settings-subsystem.md)
* [Module Overview](limen-audio-settings-overview.md)
