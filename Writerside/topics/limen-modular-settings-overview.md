# LimenModularSettings Module

`LimenModularSettings` is a `Runtime` module in the [LimenCore](limen-core-overview.md) plugin and loads in the `Default` phase. It is the base for data-driven player settings:

* Setting classes with separate current, applied, and default values.
* A per local player subsystem that hosts, saves, resets, and reapplies them.
* UMG classes that build a categorized settings menu from the registered settings.

The module defines no game-specific options and no concrete subsystem. Your code, or another module, derives them. The one setting class that can be instantiated as it is, `ULimenToggleSetting`, is a stored on/off flag with no side effects.

## Dependencies

| Visibility | Modules |
| :--- | :--- |
| Public | `Core`, `DeveloperSettings`, `UMG`, `LimenCore`, `LimenWidgets`, `LimenSaveSystem`, `LimenStorage` |
| Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `InputCore` |

Add the module to your own `.Build.cs`:

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenModularSettings", "LimenStorage" });
```

## Module Startup

`FLimenModularSettingsModule::StartupModule()` and `ShutdownModule()` are empty. The module registers nothing by hand.

## Systems

| System | What it covers | Quick Start |
| :--- | :--- | :--- |
| [Setting Types](limen-modular-settings-system-setting-types.md) | Value, selection, and toggle settings, the apply, reapply, and load flows, and the console variable helper. | [Quick Start](limen-modular-settings-quickstart-setting-types.md) |
| [Settings Subsystem](limen-modular-settings-system-settings-subsystem.md) | Registration, persistence, reset, reapply on possession changes, developer settings, and the listener component. | [Quick Start](limen-modular-settings-quickstart-settings-subsystem.md) |
| [Settings Widgets](limen-modular-settings-system-settings-widgets.md) | Generated settings list, entry widget base classes, and the selection combo box. | [Quick Start](limen-modular-settings-quickstart-settings-widgets.md) |

A typical integration follows that order: define settings, host them in a subsystem, then build the menu.

```text
ULimenSetting subclasses          what each option does
        | created by
ULimenModularSettingsSubsystem    one instance per local player: save, reset, reapply
        | read by
ULimenSettingsListWidget          one entry widget per setting
```

## API Reference

| Type | Header | System |
| :--- | :--- | :--- |
| [`ULimenSetting`](limen-modular-settings-api-ulimen-setting.md) | `Settings/LimenSetting.h` | Setting Types |
| [`ULimenValueSetting`](limen-modular-settings-api-ulimen-value-setting.md) | `Settings/LimenValueSetting.h` | Setting Types |
| [`ULimenSelectionSetting`](limen-modular-settings-api-ulimen-selection-setting.md) | `Settings/LimenSelectionSetting.h` | Setting Types |
| [`ULimenToggleSetting`](limen-modular-settings-api-ulimen-toggle-setting.md) | `Settings/LimenSelectionSetting.h` | Setting Types |
| [`FSelectionSettingEntry`](limen-modular-settings-api-f-selection-setting-entry.md) | `Settings/LimenSelectionSetting.h` | Setting Types |
| [`FLimenSettingInterface`](limen-modular-settings-api-flimen-setting-interface.md) | `Interfaces/SettingInterfaces.h` | Setting Types |
| [`TLimenSettingInterface`](limen-modular-settings-api-tlimen-setting-interface.md) | `Interfaces/SettingInterfaces.h` | Setting Types |
| [`FConsoleSetting`](limen-modular-settings-api-fconsole-setting.md), [`TConsoleSetting`](limen-modular-settings-api-tconsole-setting.md), [`TConsoleSettingPtr`](limen-modular-settings-api-tconsole-setting-ptr.md), `FConsoleSettingPtr` (alias) | `Interfaces/SettingInterfaces.h` | Setting Types |
| [`ULimenModularSettingsSubsystem`](limen-modular-settings-api-ulimen-modular-settings-subsystem.md) | `Subsystems/LimenModularSettingsSubsystem.h` | Settings Subsystem |
| [`ULimenModularSettingsSubsystemDeveloperSettings`](limen-modular-settings-api-ulimen-modular-settings-subsystem-developer-settings.md) | `Developer/LimenModularSettingsSubsystemDeveloperSettings.h` | Settings Subsystem |
| [`ULimenSettingsSaveData`](limen-modular-settings-api-ulimen-settings-save-data.md) | `SaveData/LimenSettingsSaveData.h` | Settings Subsystem |
| [`ULimenModularSettingListener`](limen-modular-settings-api-ulimen-modular-setting-listener.md) | `Components/LimenModularSettingListener.h` | Settings Subsystem |
| [`FLimenListenedSetting`](limen-modular-settings-api-flimen-listened-setting.md) | `Components/LimenModularSettingListener.h` | Settings Subsystem |
| [`ULimenSettingsListWidget`](limen-modular-settings-api-ulimen-settings-list-widget.md) | `UMG/LimenModularSettingsListWidget.h` | Settings Widgets |
| [`ULimenSettingWidget`](limen-modular-settings-api-ulimen-setting-widget.md) | `UMG/LimenModularSettingsListWidget.h` | Settings Widgets |
| [`ULimenValueSettingWidget`](limen-modular-settings-api-ulimen-value-setting-widget.md) | `UMG/LimenModularSettingsListWidget.h` | Settings Widgets |
| [`ULimenSelectionSettingWidget`](limen-modular-settings-api-ulimen-selection-setting-widget.md) | `UMG/LimenModularSettingsListWidget.h` | Settings Widgets |
| [`ULimenComboBoxSettingEntry`](limen-modular-settings-api-ulimen-combo-box-setting-entry.md) | `UMG/LimenComboBoxSettingEntry.h` | Settings Widgets |
| [`FLimenModularSettingsModule`](limen-modular-settings-api-flimen-modular-settings-module.md) | `LimenModularSettings.h` | Module |

## Behavior to Know Before Integrating

* Every concrete setting class must implement `ApplySettingImplementation`. A Blueprint cannot.
* A setting applies its default while it is initialized, before any saved value is loaded.
* A saved value is restored even if the setting is not editable, but it is pushed to the game only if `CanEdit()` is `true`.
* Reapplying on a controller or pawn change pushes the applied value. Pending edits are kept and nothing is saved.
* The base subsystem does not read the developer settings. Your subclass does.

Each system page lists its limitations.

## Automation Tests

The files in `Private/Tests/` are compiled only with `WITH_DEV_AUTOMATION_TESTS`.

| Test | What it checks |
| :--- | :--- |
| `Limen.ModularSettings.Selection.ApplyState` | Selection validation, pending and applied state, and reset. |
| `Limen.ModularSettings.Value.BoundsAndApplyState` | Inclusive range, step from decimals, pending and applied state, and reset. |
| `Limen.ModularSettings.RegisterAndReset` | Single initialization, lookup, editability, and single and bulk reset. |
| `Limen.ModularSettings.Value.InvalidRanges` | Non-finite values and malformed ranges are rejected. |

The tests do not cover saving and loading, possession changes, the listener component, the toggle setting, or the widgets.
