# LimenKeyBindSettings Module

`LimenKeyBindSettings` is a runtime module in the [Limen](limen-overview.md) plugin and loads in the `Default` phase. It builds player input options on top of Enhanced Input and the `LimenModularSettings` module:

* It copies the configured Input Mapping Contexts for each local player and applies them for the current player controller and pawn.
* It creates one persisted key-bind setting for each player-mappable key.
* It provides an async action that waits for the player to press a replacement key.
* It provides a sensitivity setting that writes to a Scalar input modifier.

It provides no key-bind menu. The only UI it opens is the prompt modal shown during a rebind.

## Dependencies

| Visibility | Modules |
| :--- | :--- |
| Public | `Core`, `Engine`, `DeveloperSettings`, `EnhancedInput`, `InputCore`, `UMG`, `LimenCore`, `LimenModularSettings`, `LimenModals`, `LimenWidgets` |
| Private | `CoreUObject`, `Slate`, `SlateCore`, `LimenStorage`, `LimenGameFramework` |

Add the module to your own `.Build.cs`:

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "LimenKeyBindSettings", "LimenModularSettings", "Core", "CoreUObject", "Engine", "EnhancedInput", "InputCore" });
```

Private dependencies are not re-exported. The [Key Rebinding](limen-key-bind-settings-quickstart-key-rebinding.md) action takes an `ALimenPlayerControllerBase*`, so code that works with that type also needs `LimenGameFramework`.

`Limen.uplugin` requires the `LimenCore` plugin. This documentation places [LimenModularSettings](limen-modular-settings-overview.md), [LimenModals](limen-modals-overview.md), [LimenStorage](limen-storage-overview.md), [LimenWidgets](limen-widgets-overview.md), and [LimenGameFramework](limen-game-framework-overview.md) under that plugin. No source file in this module includes a `LimenStorage` header directly.

<!-- TODO: verify against LimenCore.uplugin that it provides LimenModularSettings, LimenModals, LimenStorage, LimenWidgets and LimenGameFramework -->

## Module Startup

`FLimenKeyBindSettingsModule::StartupModule()` and `FLimenKeyBindSettingsModule::ShutdownModule()` are empty. The module registers nothing by hand.

## Configuration

All configuration is on `ULimenKeyBindDeveloperSettings`, shown in Project Settings as **Limen - Key Bind Settings** and declared with `Config="Limen"`.

| Member | Declared in | Effect |
| :--- | :--- | :--- |
| `PlayerMappingContexts` | This module | Map of player controller class to Input Mapping Context. |
| `PawnMappingContexts` | This module | Map of pawn class to Input Mapping Context. |
| `bUseSubsystem` | External base class | `ULimenKeyBindSubsystem` is created only when this is `true`. |
| `bEnableSavesInEditor` | External base class | Controls saving in editor builds. |
| `SettingsList` | External base class | Extra setting classes to create, such as sensitivity settings. |

<!-- TODO: verify the declared types, defaults and config specifiers of bUseSubsystem, bEnableSavesInEditor and SettingsList in ULimenModularSettingsSubsystemDeveloperSettings -->

## Systems

| System | What it covers | Quick Start |
| :--- | :--- | :--- |
| [Input Mapping Contexts](limen-key-bind-settings-system-mapping-contexts.md) | Runtime context copies, class-based lookup, and applying contexts to the local player. | [Quick Start](limen-key-bind-settings-quickstart-mapping-contexts.md) |
| [Key Bindings](limen-key-bind-settings-system-key-bindings.md) | Player-mappable key metadata, editing, applying, resetting, and persistence. | [Quick Start](limen-key-bind-settings-quickstart-key-bindings.md) |
| [Key Rebinding](limen-key-bind-settings-system-key-rebinding.md) | Waiting for a key press with a modal prompt and a timeout. | [Quick Start](limen-key-bind-settings-quickstart-key-rebinding.md) |
| [Input Sensitivity](limen-key-bind-settings-system-input-sensitivity.md) | A value setting that scales one Input Action. | [Quick Start](limen-key-bind-settings-quickstart-input-sensitivity.md) |

## Public Types

| Type | Header | System |
| :--- | :--- | :--- |
| [`ULimenKeyBindSubsystem`](limen-key-bind-settings-api-ulimen-key-bind-subsystem.md) | `Subsystems/LimenKeyBindSubsystem.h` | Input Mapping Contexts, Key Bindings |
| [`ULimenInputBindingsLocalPlayerSubsystem`](limen-key-bind-settings-api-ulimen-input-bindings-local-player-subsystem.md) | `Subsystems/LimenInputBindingsLocalPlayerSubsystem.h` | Input Mapping Contexts |
| [`ULimenKeyBindDeveloperSettings`](limen-key-bind-settings-api-ulimen-key-bind-developer-settings.md) | `Developer/LimenKeyBindDeveloperSettings.h` | Input Mapping Contexts, Key Bindings |
| [`ULimenKeyBind`](limen-key-bind-settings-api-ulimen-key-bind.md) | `Settings/LimenKeyBind.h` | Key Bindings |
| [`FSaveableEnhancedActionKeyMapping`](limen-key-bind-settings-api-f-saveable-enhanced-action-key-mapping.md) | `Settings/LimenKeyBind.h` | Key Bindings |
| [`ULimenPlayerMappableKeySettings`](limen-key-bind-settings-api-ulimen-player-mappable-key-settings.md) | `MappableKeySettings/LimenPlayerMappableKeySettings.h` | Key Bindings |
| [`EInputActionHandlingType`](limen-key-bind-settings-api-e-input-action-handling-type.md) | `MappableKeySettings/LimenPlayerMappableKeySettings.h` | Key Bindings |
| [`ULimenAsyncActionKeyRebind`](limen-key-bind-settings-api-ulimen-async-action-key-rebind.md) | `AsyncActions/LimenAsyncActionKeyRebind.h` | Key Rebinding |
| [`ALimenInputListener`](limen-key-bind-settings-api-alimen-input-listener.md) | `AsyncActions/LimenAsyncActionKeyRebind.h` | Key Rebinding (not exported) |
| [`ULimenSensitivitySetting`](limen-key-bind-settings-api-ulimen-sensitivity-setting.md) | `Settings/LimenSensitivitySetting.h` | Input Sensitivity |
| [`FLimenKeyBindSettingsModule`](limen-key-bind-settings-api-flimen-key-bind-settings-module.md) | `LimenKeyBindSettings.h` | Module |

## Known Issues

Read these before using the module. Each system page has the details.

* Mappings that do not use `ULimenPlayerMappableKeySettings` get no key-bind setting. A warning is logged.
* A `ULimenKeyBind` added through `SettingsList` has no live mapping, and applying it dereferences null.
* A pawn that is already invalid when the pawn changes leaves its mapping context applied.
* The rebind countdown stops while the game is paused, although a key press is still captured.
* `ULimenSensitivitySetting` dereferences empty entries in a mapping's modifier list.

## Automation Tests

`Private/Tests/LimenKeyBindTests.cpp` is compiled only with `WITH_DEV_AUTOMATION_TESTS`.

| Test | What it checks |
| :--- | :--- |
| `Limen.Input.Mappings.Lookup` | Lookup of contexts and mappings by action, missing and null actions, and first-context precedence. |
| `Limen.Input.Mappings.Replacement` | `SetActionKeyMappingByAction` changes only the matching mapping and rejects a different action. |
| `Limen.Input.Mappings.ClassSpecificity` | The most derived configured class wins, and null arguments are safe. |
| `Limen.Input.Mappings.KeySerialization` | Keyboard, mouse, gamepad, and invalid keys survive a save and load round trip. |

The test file selects the application context flag by engine version, so it covers both sides of the UE 5.5 rename. `Limen.uplugin` names UE 5.3.

No test in this module covers `ULimenKeyBind` settings behavior, the local player subsystem, the rebind action, or the sensitivity setting.
