# LimenAudioSettings Module

`LimenAudioSettings` is a runtime module in the [Limen](limen-overview.md) plugin and loads in the `Default` phase. It builds audio options on top of the `LimenModularSettings` module: a settings subsystem that creates the setting classes listed in Project Settings, a volume setting that drives an FMOD Studio bus and/or an Unreal Sound Class (directly or through a Sound Mix), and a dynamic range (Night Mode) setting that drives an FMOD global parameter. It provides no UI widgets.

## Dependencies

| Visibility | Modules |
| :--- | :--- |
| Public | `Core`, `LimenModularSettings` |
| Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `DeveloperSettings`, `FMODStudio`, `LimenCore`, `LimenSaveSystem`, `LimenStorage` |

Add the module to your own `.Build.cs`:

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "LimenAudioSettings", "LimenModularSettings", "Core", "CoreUObject", "Engine" });
```

Private dependencies are not re-exported. Add `DeveloperSettings` when your code includes `Developer/LimenAudioDeveloperSettings.h`, and add `FMODStudio` when your code calls FMOD itself.

The module's sources include no headers from Slate, `LimenSaveSystem`, or `LimenStorage`. Saving and loading is left to the `LimenModularSettings` base classes, which are outside this module.

<!-- TODO: verify which plugin provides LimenModularSettings, LimenSaveSystem and LimenStorage; Limen.uplugin does not list a plugin with any of these names -->

## Module Startup

`FLimenAudioSettingsModule::StartupModule()` and `FLimenAudioSettingsModule::ShutdownModule()` are empty. The module registers nothing by hand.

## Systems

| System | What it covers | Quick Start |
| :--- | :--- | :--- |
| [Audio Settings Subsystem](limen-audio-settings-system-settings-subsystem.md) | Creates the configured setting objects and supplies the save-data name `AudioSettings`. | [Quick Start](limen-audio-settings-quickstart-settings-subsystem.md) |
| [Volume Levels](limen-audio-settings-system-volume-levels.md) | A `0`–`1` value setting applied to an FMOD Studio bus and/or a Sound Class, optionally through a Sound Mix. | [Quick Start](limen-audio-settings-quickstart-volume-levels.md) |
| [Dynamic Range Compression](limen-audio-settings-system-dynamic-range-compression.md) | A Normal / Night Mode selection written to an FMOD global parameter. | [Quick Start](limen-audio-settings-quickstart-dynamic-range-compression.md) |

## Public Types

| Type | Header | System |
| :--- | :--- | :--- |
| [`ULimenAudioSettingsSubsystem`](limen-audio-settings-api-ulimen-audio-settings-subsystem.md) | `Subsystems/LimenAudioSettingsSubsystem.h` | Audio Settings Subsystem |
| [`ULimenAudioDeveloperSettings`](limen-audio-settings-api-ulimen-audio-developer-settings.md) | `Developer/LimenAudioDeveloperSettings.h` | Audio Settings Subsystem |
| [`ULimenVolumeLevelSetting`](limen-audio-settings-api-ulimen-volume-level-setting.md) | `Settings/LimenVolumeLevelSetting.h` | Volume Levels |
| [`ULimenDynamicAudioRangeCompressionSetting`](limen-audio-settings-api-ulimen-dynamic-audio-range-compression-setting.md) | `Settings/LimenDynamicAudioRangeCompressionSetting.h` | Dynamic Range Compression |
| [`FLimenAudioSettingsModule`](limen-audio-settings-api-flimen-audio-settings-module.md) | `LimenAudioSettings.h` | Module |

## Known Issues

Read these before using the module. Each system page has the details.

* A `SettingsList` entry that points to a missing or renamed class is logged and skipped, so that option is absent at runtime.
* A volume setting looks up its FMOD bus only in `SetDefaults()`. If FMOD or the bank is not ready then, later applies do not retry.
* The default FMOD bus name is `bus:/`, so a volume setting that does not change it controls the FMOD master bus.
* A volume setting with a `SoundMix` pushes the mix on every apply and never pops it.

## Automation Tests

Both files in `Private/Tests/` are compiled only with `WITH_DEV_AUTOMATION_TESTS`.

| Test | Needs | What it checks |
| :--- | :--- | :--- |
| `Limen.Settings.Audio.NoRuntime.Volume` | No FMOD runtime, for example `-game -nosound` | The volume setting still drives the Sound Class and does not crash. |
| `Limen.Settings.Audio.NoRuntime.DynamicRange` | No FMOD runtime | Selections are kept and applied without FMOD. |
| `LimenIntegration.Audio.Settings.VolumeBus` | Audio-enabled `-game` or PIE with the Master bank loaded | The bus volume reads back as `0.25`, `0`, and `1`. Choose the bus with `-LimenAudioBus=<path>` (default `bus:/`). |
| `LimenIntegration.Audio.Settings.DynamicRange` | Audio-enabled runtime with a writable global parameter covering `0` to `1` | The parameter reads back the selected value. Choose it with `-LimenDynamicRangeParameter=<name>` (default `PA_DynamicRangeCompression`). |

The two `NoRuntime` tests select the application context mask by engine version, using one spelling before 5.5 and another from 5.5 on.

No test in this module covers the subsystem, developer settings, Sound Mix routing, or saving and loading.
