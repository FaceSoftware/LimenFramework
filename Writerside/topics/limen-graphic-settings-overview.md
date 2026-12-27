# LimenGraphicSettings Module

`LimenGraphicSettings` is a runtime module in the [Limen](limen-overview.md) plugin and loads in the `Default` phase. It builds video and graphics options on top of the `LimenModularSettings` module: a settings subsystem creates the setting classes listed in Project Settings, and each setting drives `UGameUserSettings`, console variables, the game window, a camera component, or a camera post-process modifier. It provides no options-menu widgets. Two settings can open modals through `ULimenModalsSubsystem`.

## Dependencies

| Visibility | Modules |
| :--- | :--- |
| Public | `Core`, `DeveloperSettings`, `LimenModularSettings` |
| Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `RHI`, `ApplicationCore`, `LimenCore`, `LimenSaveSystem`, `LimenStorage`, `LimenModals`, `LimenWidgets` |

Add the module to your own `.Build.cs`:

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "LimenGraphicSettings", "LimenModularSettings", "Core", "CoreUObject", "Engine", "LimenCore" });
```

Private dependencies are not re-exported, but some public headers of this module include their types:

* The subsystem, camera modifier, and tickable resolution headers include `Engine` headers.
* `LimenGlobalIlluminationSetting.h` and `LimenOverallQualitySetting.h` include `LimenCore` headers.

`LimenModularSettings`, `LimenSaveSystem`, `LimenStorage`, `LimenModals`, and `LimenWidgets` are not plugin names in `Limen.uplugin`. This documentation groups them under the `LimenCore` plugin, which `Limen.uplugin` requires.

## Module Startup

`FLimenGraphicSettingsModule::StartupModule()` and `FLimenGraphicSettingsModule::ShutdownModule()` are empty. The module registers nothing by hand.

## Systems

| System | What it covers | Quick Start |
| :--- | :--- | :--- |
| [Graphic Settings Subsystem](limen-graphic-settings-system-settings-subsystem.md) | Creation of the configured settings, save-data name `GraphicSettings`, and player-controller handling. | [Quick Start](limen-graphic-settings-quickstart-settings-subsystem.md) |
| [Post-Process Effects](limen-graphic-settings-system-post-process-effects.md) | The camera modifier pipeline, brightness, motion blur, chromatic aberration, blendables, and the depth-of-field toggle. | [Quick Start](limen-graphic-settings-quickstart-post-process-effects.md) |
| [Display Settings](limen-graphic-settings-system-display-settings.md) | Window mode, resolution with confirmation, monitor, VSync, frame-rate limit, and screen percentage. | [Quick Start](limen-graphic-settings-quickstart-display-settings.md) |
| [Rendering Quality](limen-graphic-settings-system-rendering-quality.md) | Overall scalability presets and the anti-aliasing method. | [Quick Start](limen-graphic-settings-quickstart-rendering-quality.md) |
| [Lighting and Ray Tracing](limen-graphic-settings-system-lighting-and-ray-tracing.md) | Global illumination, ray tracing, Lumen hardware ray tracing, and ray-traced shadows. | [Quick Start](limen-graphic-settings-quickstart-lighting-and-ray-tracing.md) |

## Public Types

| Type | Header | System |
| :--- | :--- | :--- |
| [`ULimenGraphicalSettingsSubsystem`](limen-graphic-settings-api-ulimen-graphical-settings-subsystem.md) | `Subsystems/LimenGraphicalSettingsSubsystem.h` | Graphic Settings Subsystem |
| [`ULimenGraphicalSettingsDeveloperSettings`](limen-graphic-settings-api-ulimen-graphical-settings-developer-settings.md) | `Developer/LimenGraphicalSettingsDeveloperSettings.h` | Graphic Settings Subsystem |
| [`ULimenGraphicalSettingsCameraModifier`](limen-graphic-settings-api-ulimen-graphical-settings-camera-modifier.md) (not exported) | `CameraModifiers/LimenGraphicalSettingsCameraModifier.h` | Post-Process Effects |
| [`FUserBrightnessData`](limen-graphic-settings-api-f-user-brightness-data.md) | `Settings/LimenBrightnessSetting.h` | Post-Process Effects |
| [`ULimenBrightnessSetting`](limen-graphic-settings-api-ulimen-brightness-setting.md) | `Settings/LimenBrightnessSetting.h` | Post-Process Effects |
| [`ULimenMotionBlurSetting`](limen-graphic-settings-api-ulimen-motion-blur-setting.md) | `Settings/LimenMotionBlurSetting.h` | Post-Process Effects |
| [`ULimenChromaticAberrationSetting`](limen-graphic-settings-api-ulimen-chromatic-aberration-setting.md) | `Settings/LimenChromaticAberrationSetting.h` | Post-Process Effects |
| [`ULimenBlendableSetting`](limen-graphic-settings-api-ulimen-blendable-setting.md) | `Settings/LimenBlendableSetting.h` | Post-Process Effects |
| [`ULimenDynamicDepthOfFieldSetting`](limen-graphic-settings-api-ulimen-dynamic-depth-of-field-setting.md) | `Settings/LimenDynamicDepthOfFieldSetting.h` | Post-Process Effects |
| [`ULimenWindowModeSetting`](limen-graphic-settings-api-ulimen-window-mode-setting.md) | `Settings/LimenWindowModeSetting.h` | Display Settings |
| [`ULimenResolutionSetting`](limen-graphic-settings-api-ulimen-resolution-setting.md) | `Settings/LimenResolutionSetting.h` | Display Settings |
| [`ULimenDisplayMonitorSetting`](limen-graphic-settings-api-ulimen-display-monitor-setting.md) | `Settings/LimenDisplayMonitorSetting.h` | Display Settings |
| [`ULimenVSyncSetting`](limen-graphic-settings-api-ulimen-v-sync-setting.md) | `Settings/LimenVSyncSetting.h` | Display Settings |
| [`ULimenFramesPerSecondLimitSetting`](limen-graphic-settings-api-ulimen-frames-per-second-limit-setting.md) | `Settings/LimenFramesPerSecondLimitSetting.h` | Display Settings |
| [`ULimenScreenPercentageSetting`](limen-graphic-settings-api-ulimen-screen-percentage-setting.md) | `Settings/LimenScreenPercentageSetting.h` | Display Settings |
| [`ULimenOverallQualitySetting`](limen-graphic-settings-api-ulimen-overall-quality-setting.md) | `Settings/LimenOverallQualitySetting.h` | Rendering Quality |
| [`FOverallQualitySettingDefinition`](limen-graphic-settings-api-f-overall-quality-setting-definition.md) | `Settings/LimenOverallQualitySetting.h` | Rendering Quality |
| [`ULimenAntiAliasingSetting`](limen-graphic-settings-api-ulimen-anti-aliasing-setting.md) | `Settings/LimenAntiAliasingSetting.h` | Rendering Quality |
| [`FAntiAliasingSetting`](limen-graphic-settings-api-f-anti-aliasing-setting.md) | `Settings/LimenAntiAliasingSetting.h` | Rendering Quality |
| [`ULimenGlobalIlluminationSetting`](limen-graphic-settings-api-ulimen-global-illumination-setting.md) | `Settings/LimenGlobalIlluminationSetting.h` | Lighting and Ray Tracing |
| [`ULimenRayTracingSetting`](limen-graphic-settings-api-ulimen-ray-tracing-setting.md) | `Settings/LimenRayTracingSetting.h` | Lighting and Ray Tracing |
| [`ULimenHardwareRayTracingSetting`](limen-graphic-settings-api-ulimen-hardware-ray-tracing-setting.md) | `Settings/LimenHardwareRayTracingSetting.h` | Lighting and Ray Tracing |
| [`ULimenRayTracedShadowsSetting`](limen-graphic-settings-api-ulimen-ray-traced-shadows-setting.md) | `Settings/LimenRayTracedShadowsSetting.h` | Lighting and Ray Tracing |
| [`FLimenGraphicSettingsModule`](limen-graphic-settings-api-flimen-graphic-settings-module.md) (not exported) | `LimenGraphicSettings.h` | Module |

## Known Issues

Read these before using the module. Each system page has the details.

* The hardware ray tracing setting has no console-variable entry for its `Disabled` option, so applying that option asserts.
* The Lumen ray tracing and ray-traced shadows settings dereference the owning graphics subsystem without a `null` check.
* Dynamic depth-of-field output is unverified by this module's implementation. See the [API reference](limen-graphic-settings-api-ulimen-dynamic-depth-of-field-setting.md).
<!-- TODO: verify whether the camera component consumes the dynamic depth-of-field flag. -->
* An unresolvable `CameraModifierClass` asserts when a player controller is assigned.
* Several `SetDefaults()` implementations add delegate bindings or list entries again on every call.

## Automation Tests

The files in `Private/Tests/` are compiled only with `WITH_DEV_AUTOMATION_TESTS`.

| Test | What it checks |
| :--- | :--- |
| `Limen.Settings.Brightness.Validation` | Values inside the configured limits are accepted. Non-finite and out-of-range values are rejected, caller-supplied limits are ignored, and a rejected value leaves the current one unchanged. |
| `Limen.Settings.DisplayMonitor.Fallback` | A saved monitor falls back to the primary, then the first monitor, and handles an empty monitor list. |
| `Limen.Settings.DisplayMonitor.DefaultsLifecycle` | Repeated `SetDefaults()` does not duplicate monitors and the default is valid. Saved-selection recovery is checked only when the window cannot be moved, for example with `-RenderOffscreen`. |
| `Limen.Settings.Resolution.Confirmation` | Cancel expires the timer, accept confirms, and a missing modal stops the tick. |
| `Limen.Settings.Resolution.Formatting` | `WxH` formatting and parsing round-trip. |
| `LimenIntegration.Settings.Graphics.FrameLimit` | Values `75`, `120`, `0`, and `30` reach `UGameUserSettings` and `t.MaxFPS`. It may persist engine user settings, so use a disposable profile. |
| `LimenIntegration.Settings.Graphics.ScreenPercentage` | Values `50`, `75`, and `100` reach `r.ScreenPercentage`. |

`LimenGraphicSettingsTestFlags.h` selects the application-context mask that matches the engine version, before or after Unreal Engine 5.5.

No test in this module covers the subsystem, the post-process pipeline, ray tracing, rendering quality, or a save-and-reload round trip.
