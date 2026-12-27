# Rendering Quality

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Entry Point** | `ULimenOverallQualitySetting`, `ULimenAntiAliasingSetting` |
 **Dependencies** | `LimenModularSettings` (public); `Engine`, `LimenCore`, `LimenModals`, `LimenWidgets` (private) |

## Overview & Problem Solved

This system covers the two main image-quality choices. The overall quality setting writes a whole engine scalability preset. The anti-aliasing setting picks a method and writes the console variables that belong to it.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenOverallQualitySetting`](limen-graphic-settings-api-ulimen-overall-quality-setting.md) | Low, Medium, High, Epic, and optionally Cinematic scalability presets. |
 [`FOverallQualitySettingDefinition`](limen-graphic-settings-api-f-overall-quality-setting-definition.md) | A preset identifier plus an [`FBPQualityLevels`](limen-core-api-fbp-quality-levels.md) value. |
 [`ULimenAntiAliasingSetting`](limen-graphic-settings-api-ulimen-anti-aliasing-setting.md) | Disabled, FXAA, MSAA, TAA, or TSR. |
 [`FAntiAliasingSetting`](limen-graphic-settings-api-f-anti-aliasing-setting.md) | A selection entry plus a map of console variables. |
 `ULimenModalsSubsystem` | External. Offers a restart after a quality change. |

| Setting | `DevelopmentName` | Category | Default |
| :--- | :--- | :--- | :--- |
| Overall Quality | `setting_overallquality` | `Graphics` | High |
| Anti Aliasing Method | `setting_antialiasing` | `Graphics` | TSR |

## Lifecycle & Data Flow

### Overall quality

**Initialization.** The constructor builds all five preset definitions with `FBPQualityLevels::MakeFromQualityLevel`. Low is changed to use Medium shadow quality. The Low to Epic entries are added to the list, High is the default, and `bUseCinematicQualityLevel` is `false`.

`SetDefaults()` removes any entry with the Cinematic identifier, then adds the Cinematic entry again if `bUseCinematicQualityLevel` is `true`. A subclass or Blueprint child can therefore enable it, and repeated calls do not duplicate it. It does not call the parent `SetDefaults()`.

**Apply.**

1. The current identifier is converted to `EBPQualityLevel`. An unknown identifier hits `checkNoEntry`.
2. The preset is converted to `Scalability::FQualityLevels`.
3. The existing resolution quality is preserved, so this setting does not change it.
4. The result is assigned to `UGameUserSettings::ScalabilityQuality`, then `ApplySettings(true)` and `SaveSettings()` run.
5. For user requests only, if `r.DiscardUnusedQuality` is enabled, a consent modal says a restart is required. The console variable must exist, or `check` fails.
6. Accepting restarts the application with `Limen::Process::RestartApplication()`. In editor builds it quits the game instead. The modal is hidden in both outcomes.

The returned modal is not checked for `null`. There is no editor opt-out, so this setting also applies in PIE.

### Anti-aliasing

**Initialization.** The constructor fills the five configurations:

| Entry | Console variables |
| :--- | :--- |
| Disabled | `r.AntiAliasingMethod=0` |
| FXAA | `r.AntiAliasingMethod=1`, `r.FXAA.Quality=5` |
| MSAA | `r.AntiAliasingMethod=3`, `r.MSAACount=8` |
| TAA | `r.AntiAliasingMethod=2`, `r.TemporalAA.Quality=2` |
| TSR | `r.AntiAliasingMethod=4`, `r.TemporalAA.Quality=2`, `r.TSR.History.R11G11B10=1`, `r.TSR.History.ScreenPercentage=100`, `r.TSR.History.UpdateQuality=2`, `r.TSR.ShadingRejection.Flickering=1`, `r.TSR.RejectionAntiAliasingQuality=1`, `r.TSR.Resurrection=1` |

`SetDefaults()` calls the parent, creates one console setting per entry, named after the entry identifier, and adds the entry to the list. MSAA is added only when `IsMSAASupported()` returns `true`, which by default means `r.ForwardShading` is not `0`. The default selection is TSR.

**Apply.** The console setting whose name matches the current identifier applies its variables. A missing match fails `checkf`. Restart is not requested.

### Interaction between the two

`LimenIntegration.Settings.Graphics.FrameLimit` registers warnings saying that `SetByScalability` writes to `r.TemporalAA.Quality` and several `r.TSR.*` variables are ignored because an earlier write used the higher `SetByGameOverride` priority. This suggests that after the anti-aliasing setting has applied, an overall preset change can leave those variables unchanged.

<!-- TODO: verify the console-variable priority used by the LimenModularSettings console settings -->

### Teardown

The module does not restore scalability levels or console variables.

## Decoupling & Extension Points

* **Tune presets:** Edit `LowQualityLevels` through `CinematicQualityLevels` in a subclass or Blueprint child. Leave each `Id` unchanged so it still matches its list entry.
* **Tune anti-aliasing:** Edit the console variable maps of `NONE`, `FXAA`, `MSAA`, `TAA`, and `TSR`. `SetDefaults()` reads them.
* **MSAA rule:** Override the virtual `IsMSAASupported()`.

## Limitations & Edge Cases

* `ULimenAntiAliasingSetting::SetDefaults()` appends entries on every call, so a second call duplicates options.
* A saved MSAA choice is not in the list on a deferred-shading project.
* The overall quality setting calls `SaveSettings()` itself, independently of the Limen save data.
* Changing quality levels through other code does not update the selected entry.

<!-- TODO: verify how the base selection setting handles a saved identifier that is not in the list, and whether it calls SetDefaults more than once -->

## Related
* [Quick Start: Rendering Quality](limen-graphic-settings-quickstart-rendering-quality.md)
* [Graphic Settings Subsystem](limen-graphic-settings-system-settings-subsystem.md)
* [Module Overview](limen-graphic-settings-overview.md)
