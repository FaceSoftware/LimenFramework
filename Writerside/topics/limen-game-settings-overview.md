# LimenGameSettings

 | |
 :--- | :--- |
 **Plugin** | `Limen` (Limen Framework 1.0, beta and experimental, engine association 5.3) |
 **Module** | `LimenGameSettings` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |

## Overview

`LimenGameSettings` provides the gameplay-facing options of a game on top of the modular settings framework (`LimenModularSettings`). It contributes:

* A settings subsystem, `ULimenGameSettingsSubsystem`, that creates the setting objects listed in the project configuration and uses the save-data name `GameSettings`.
* A developer settings class, `ULimenGameSettingsDeveloperSettings`, shown with the section name `Limen - Game Settings`.
* Three ready-made settings: display language, camera shakes, and tutorial messages.

The three settings are not registered automatically by the module. Each one is created only if its class is listed in `SettingsList`.

The module class, `FLimenGameSettingsModule`, has empty `StartupModule()` and `ShutdownModule()` implementations. All runtime behavior comes from the subsystem and the setting objects.

## Dependencies

From `LimenGameSettings.Build.cs`:

 Visibility | Modules |
 :--- | :--- |
 Public | `Core`, `DeveloperSettings`, `LimenModularSettings` |
 Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `LimenCore`, `LimenNotifications`, `LimenSaveSystem`, `LimenStorage`, `LimenLocomotion`, `LimenHints`, `LimenGameFramework` |

Among the Limen modules, the source includes headers from [`LimenModularSettings`](limen-modular-settings-overview.md), [`LimenHints`](limen-hints-overview.md), and [`LimenGameFramework`](limen-game-framework-overview.md). No source file in this module includes a header from `LimenCore`, `LimenNotifications`, `LimenSaveSystem`, `LimenStorage`, or `LimenLocomotion`, although `Build.cs` lists them. The same is true of `Slate` and `SlateCore`.

## Systems

 System | Purpose | Guides |
 :--- | :--- | :--- |
 Game Settings Subsystem | Enables the subsystem, loads the configured settings, and selects the editor storage behavior. | [Architecture](limen-game-settings-system-settings-subsystem.md), [Quick Start](limen-game-settings-quickstart-settings-subsystem.md) |
 Display Language | Lists the game's localized cultures and applies the selected one. | [Architecture](limen-game-settings-system-culture.md), [Quick Start](limen-game-settings-quickstart-culture.md) |
 Camera Shakes | Enables or disables the player's camera-shake modifier. | [Architecture](limen-game-settings-system-camera-shake.md), [Quick Start](limen-game-settings-quickstart-camera-shake.md) |
 Tutorial Messages | Enables or disables hints on the game mode's hints manager. | [Architecture](limen-game-settings-system-hints.md), [Quick Start](limen-game-settings-quickstart-hints.md) |

## Public Types

 Type | Header | System |
 :--- | :--- | :--- |
 [`FLimenGameSettingsModule`](limen-game-settings-api-flimen-game-settings-module.md) | `LimenGameSettings.h` | Module entry point |
 [`ULimenGameSettingsSubsystem`](limen-game-settings-api-ulimen-game-settings-subsystem.md) | `Subsystems/LimenGameSettingsSubsystem.h` | Game Settings Subsystem |
 [`ULimenGameSettingsDeveloperSettings`](limen-game-settings-api-ulimen-game-settings-developer-settings.md) | `Developer/LimenGameSettingsDeveloperSettings.h` | Game Settings Subsystem |
 [`ULimenCultureSetting`](limen-game-settings-api-ulimen-culture-setting.md) | `Settings/LimenCultureSetting.h` | Display Language |
 [`ULimenCameraShakeSetting`](limen-game-settings-api-ulimen-camera-shake-setting.md) | `Settings/LimenCameraShakeSetting.h` | Camera Shakes |
 [`ULimenHintsSetting`](limen-game-settings-api-ulimen-hints-setting.md) | `Settings/LimenHintsSetting.h` | Tutorial Messages |

## Automation Tests

The module contains two tests, compiled when `WITH_DEV_AUTOMATION_TESTS` is set. Both cover the display language setting.

 Test | Filter | What it checks |
 :--- | :--- | :--- |
 `Limen.Settings.Culture.Defaults` | Engine | At least one culture is offered, reinitializing does not duplicate options, ids are unique, and the default is the current culture. |
 `LimenIntegration.Settings.Culture.RuntimeApply` | Product | Every offered culture can be selected and applied, and the engine culture and language follow. The original culture state is restored afterwards. |
