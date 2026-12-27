# Game Settings Subsystem

 | |
 :--- | :--- |
 **Module** | `LimenGameSettings` |
 **Entry Point** | `ULimenGameSettingsSubsystem` |
 **Dependencies** | `LimenModularSettings`, `DeveloperSettings`, `Core`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

Gameplay options such as language or camera shakes need one owner that creates them, keeps them, and stores them apart from other settings groups. `ULimenGameSettingsSubsystem` is that owner for game settings. It specializes `ULimenModularSettingsSubsystem` and only defines what is specific to this group:

* The save-data name (`GameSettings`).
* Whether the subsystem is created at all.
* Whether storage is used in the editor.
* Which setting classes are instantiated.

Use it for player-facing gameplay options. The set of options is data driven: add a setting class to `SettingsList` instead of editing the subsystem.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenGameSettingsSubsystem`](limen-game-settings-api-ulimen-game-settings-subsystem.md) | Creates and registers the configured settings. |
 [`ULimenGameSettingsDeveloperSettings`](limen-game-settings-api-ulimen-game-settings-developer-settings.md) | Project configuration (`Config="Limen"`, section name `Limen - Game Settings`). |
 [`ULimenModularSettingsSubsystem`](limen-modular-settings-api-ulimen-modular-settings-subsystem.md) | Base class from `LimenModularSettings`. Holds the registered items. |
 [`ULimenModularSettingsSubsystemDeveloperSettings`](limen-modular-settings-api-ulimen-modular-settings-subsystem-developer-settings.md) | Base class from `LimenModularSettings`. The subsystem reads `bUseSubsystem`, `bEnableSavesInEditor`, and `SettingsList` from it. |
 [`ULimenSetting`](limen-modular-settings-api-ulimen-setting.md) | Base type of every object created from `SettingsList`. |

The subsystem has no compile-time knowledge of the concrete settings. It references them only through the class entries in configuration.

<!-- TODO: verify the base class of ULimenModularSettingsSubsystem (and therefore the subsystem lifetime, e.g. UGameInstanceSubsystem). It is declared in LimenModularSettings, outside this module. -->
<!-- TODO: verify declarations and default values of bUseSubsystem, bEnableSavesInEditor and SettingsList in ULimenModularSettingsSubsystemDeveloperSettings. -->

## Lifecycle & Data Flow

### 1. Initialization

1. The constructor sets `SaveDataName` to `GameSettings`.
2. `ShouldCreateSubsystem(Outer)` first calls the base implementation and returns `false` if that fails. Otherwise it returns `bUseSubsystem` from the default object of `ULimenGameSettingsDeveloperSettings`.
3. The base class calls `LoadDefaultSettingsList()`. This override does **not** call `Super`, so only the configured list is used.
4. The default developer settings object is cached in `SubsystemSettings`.
5. For each entry of `SettingsList`, in configured order:
    * A null (unset) entry is skipped without a log message.
    * The class is loaded with `LoadSynchronous()`.
    * If loading yields no class (for example, the class was renamed or deleted), a warning is logged to `LogLimenGameSettings` and the entry is skipped. The message is `Skipping setting class that failed to load: <path>`.
    * A setting is created with `NewObject<ULimenSetting>(this, ...)`, so the subsystem is its outer.
    * `check(NewSetting != nullptr)` runs.
    * `InitializeSetting(this)` is called on the setting.
    * `AddItem(NewSetting)` registers it.

A setting is initialized **before** it is added, so during `InitializeSetting` it is not yet in the item list, and neither are the entries that follow it.

<!-- TODO: verify when the base class calls LoadDefaultSettingsList and what InitializeSetting does (defaults, loading saved values, applying). -->

### 2. Runtime Execution

This module adds no runtime logic to the subsystem. Value changes, applying, and persistence are handled by `LimenModularSettings`. Each concrete setting overrides `ApplySettingImplementation` to push its value into the game.

In editor builds (`WITH_EDITOR`), `UseStorageInEditor()` returns `bEnableSavesInEditor`. It does not call the base implementation.

<!-- TODO: verify how the base class uses SaveDataName and UseStorageInEditor to load and save values. -->

### 3. Teardown

The module does not override `Deinitialize()` and performs no cleanup of its own.

## Decoupling & Extension Points

* **Add a setting:** derive from `ULimenSetting` or one of its subclasses and add the class to `SettingsList`. The subsystem needs no changes.
* **Remove a setting:** remove its entry from `SettingsList`.
* **Customize a built-in setting:** subclass it and list the subclass instead of the original.
* **Subclass the subsystem:** `LoadDefaultSettingsList()` is a protected virtual. A subclass still passes through the `bUseSubsystem` gate if it calls `Super::ShouldCreateSubsystem`. It also inherits the `GameSettings` save-data name unless its constructor changes it.

<!-- TODO: verify whether the base ShouldCreateSubsystem suppresses the parent class when a subclass exists. This module does not, so a subclass may run alongside ULimenGameSettingsSubsystem with the same save-data name. -->

## Limitations & Edge Cases

* Setting classes are loaded synchronously, on the thread that initializes the subsystem.
* Unset and unloadable entries do not stop initialization; the remaining entries are still processed. The affected setting is simply absent.
* This module adds no replication, RPCs, or ticking.
* This module does not remove duplicate entries from `SettingsList`.
<!-- TODO: verify whether AddItem rejects duplicate settings. -->
* With `bUseSubsystem` disabled the subsystem does not exist, so every caller must handle a null pointer.

## Related

* [Quick Start: Game Settings Subsystem](limen-game-settings-quickstart-settings-subsystem.md)
* [Module Overview](limen-game-settings-overview.md)
