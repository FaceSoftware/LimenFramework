# Volume Levels

 | |
 :--- | :--- |
 **Module** | `LimenAudioSettings` |
 **Entry Point** | `ULimenVolumeLevelSetting` |
 **Dependencies** | `LimenModularSettings` (public); `Engine`, `FMODStudio`, `LimenCore` (private) |

## Overview & Problem Solved

A game that mixes FMOD audio with Unreal audio needs one slider to reach both. `ULimenVolumeLevelSetting` holds a single value and writes it to an FMOD Studio bus, an Unreal Sound Class, or both. The Sound Class can be changed directly or through a Sound Mix class override. Create one child class for each slider, such as master, music, or effects.

For an option that switches the mix between fixed choices, use [Dynamic Range Compression](limen-audio-settings-system-dynamic-range-compression.md) instead.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenVolumeLevelSetting`](limen-audio-settings-api-ulimen-volume-level-setting.md) | `Blueprintable` value setting. Resolves the FMOD bus and applies the value. |
 `ULimenValueSetting` | External base class that stores the current, applied, and default values. |
 `USoundClass` | Optional Unreal target. |
 `USoundMix` | Optional route to the Sound Class. It receives a class override and is pushed as a modifier. |
 `FMOD::Studio::Bus` | Optional FMOD target, resolved from `FmodBusName`. |

### Configuration

| Property | Type | Default | Effect |
| :--- | :--- | :--- | :--- |
| `SoundClass` | `TObjectPtr<USoundClass>` | unset | Unreal target. Without it, the setting does nothing to Unreal audio. |
| `SoundMix` | `TObjectPtr<USoundMix>` | unset | With `SoundClass`, applies the value through this mix and leaves the class asset unchanged. |
| `FmodBusName` | `FString` | `bus:/` | Bus name or full bus path. Empty disables the FMOD target. |

The Unreal route depends on which assets are assigned:

| `SoundClass` | `SoundMix` | Effect on apply |
| :--- | :--- | :--- |
| unset | any | No Unreal audio change. |
| set | unset | The value is written to `SoundClass->Properties.Volume`. |
| set | set | The value is set as a class override in `SoundMix`, and the mix is pushed. Needs a world. |

The constructor also sets these inherited members:

| Member | Value |
| :--- | :--- |
| `DevelopmentName` | `setting_` |
| `DisplayName`, `Category` | Empty text |
| `DecimalsDisplayed` | `2` |
| `ValueRange` | `0.0` and `1.0` |
| `DefaultSettingValue` | `1.0` |

The public constant `FmodBusPrefix` is `bus:/`.

## Lifecycle & Data Flow

1. **Initialization:** The constructor sets the defaults above and clears the cached bus pointer.
2. **Bus resolution (`SetDefaults`):**
    1. Calls the base `SetDefaults()` and clears the cached bus.
    2. Stops here if `FmodBusName` is empty.
    3. Uses the name as the path if it already contains `bus:/`. Otherwise it adds that prefix, so `Music` becomes `bus:/Music`.
    4. Stops silently if the `FMODStudio` module or the runtime Studio system is not available.
    5. Calls `getBus`. On failure it clears the pointer and logs an error through `LogTemp`: `Failed to get Bus (name: '...')!` followed by the FMOD error text.
3. **Apply (`ApplySettingImplementation`):**
    1. Clears the cached bus if the FMOD runtime is not available.
    2. Calls `setVolume` with the current value if a bus is cached. The result is not checked.
    3. Returns if `SoundClass` is not set.
    4. Without a `SoundMix`, writes the current value to `SoundClass->Properties.Volume`.
    5. With a `SoundMix` and a non-null `GetWorld()`, calls `UGameplayStatics::SetSoundMixClassOverride` with the current value as volume, pitch `1.0`, fade-in time `0.0`, and apply-to-children `true`. It then calls `UGameplayStatics::PushSoundMixModifier`.
    6. With a `SoundMix` but no world, the Unreal write is skipped. The FMOD write above has already happened.
4. **Re-apply on player controller change:** `ShouldReApplyOnPlayerControllerChange()` returns `true` when both `SoundMix` and `SoundClass` are set. Otherwise it returns the base class answer. The source notes that this re-apply picks up a value that was skipped for lack of a world.
5. **Save and load:** `PreDataSaved()` and `PostDataLoaded()` only call the base class.
6. **Teardown:** Nothing restores the previous bus or Sound Class volume, and the Sound Mix is not popped.

The `bUserRequest` argument has no effect. The override does not call the base `ApplySettingImplementation`.

<!-- TODO: verify that InitializeSetting calls SetDefaults, and when the base class applies the setting after loading saved data -->
<!-- TODO: verify which base-class code calls ShouldReApplyOnPlayerControllerChange, and whether a base class overrides GetWorld -->

## Decoupling & Extension Points

* **Data only:** Make a Blueprint child and fill in `SoundClass`, `FmodBusName`, and optionally `SoundMix`.
* **C++ child:** Set the protected properties in your constructor.
* **Extra targets:** Override `SetDefaults()` or `ApplySettingImplementation()` and call the parent version.
* **Re-apply policy:** Override `ShouldReApplyOnPlayerControllerChange()` if a custom target also depends on the world.
* **Single backend:** For Unreal audio only, set `FmodBusName` to an empty string. For FMOD only, leave `SoundClass` unset.

Consumers of the header do not need FMOD headers, because `FMOD::Studio::Bus` is only forward-declared.

## Limitations & Edge Cases

<warning>

The default `FmodBusName` is `bus:/`, which is the FMOD master bus path. A child class meant only for a Sound Class still changes the FMOD master volume unless you clear the name.

</warning>

<!-- TODO: verify that defaulting to the master bus is intended; the property comment says to leave the name empty if unused -->

* The bus is looked up only in `SetDefaults()`. If FMOD or the bank holding the bus is not ready at that moment, the setting never drives FMOD until `SetDefaults()` runs again.
* Applying while the FMOD runtime is unavailable drops the cached bus. It is not looked up again when the runtime returns.
* Without a `SoundMix`, the write changes the loaded Sound Class asset object itself. Other users of that asset see the new volume. In the editor, the value can remain on the asset after PIE ends.
* With a `SoundMix`, every apply pushes the mix again. The engine counts pushes, and this module never calls `PopSoundMixModifier`, so a single pop from your code does not undo repeated applies.
* Pushing the mix activates the whole asset, including any other adjustments authored in it.
* Two settings that target the same bus, or the same Sound Class by the same route, overwrite each other. The last one applied wins.
* The module does not clamp the value. Range checking depends on the base class.

<!-- TODO: verify how ULimenValueSetting::SetNewValue treats values outside ValueRange -->

## Related
* [Quick Start: Volume Levels](limen-audio-settings-quickstart-volume-levels.md)
* [`ULimenVolumeLevelSetting` API Reference](limen-audio-settings-api-ulimen-volume-level-setting.md)
* [Audio Settings Subsystem](limen-audio-settings-system-settings-subsystem.md)
* [Module Overview](limen-audio-settings-overview.md)
