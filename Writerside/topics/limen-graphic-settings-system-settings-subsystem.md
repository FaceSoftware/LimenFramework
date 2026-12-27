# Graphic Settings Subsystem

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Entry Point** | `ULimenGraphicalSettingsSubsystem` |
 **Dependencies** | `LimenModularSettings`, `Core`, `DeveloperSettings` (public); `CoreUObject`, `Engine`, `LimenCore` (private) |

## Overview & Problem Solved

A video options menu needs one owner that creates every graphics option, lets options react to each other, persists the player's choices, and keeps camera effects alive when the player controller changes. `ULimenGraphicalSettingsSubsystem` is that owner. You list setting classes in Project Settings, and the subsystem creates one object of each. You add or remove an option without changing the module.

It is a specialization of the external `ULimenModularSettingsSubsystem`. This module adds:

* The save-data name `GraphicSettings`.
* A config switch that controls whether the subsystem is created, and one that controls saving in the editor.
* A two-phase load: create every setting first, then initialize each one.
* A camera modifier attached to the player camera, and the `OnPostProcessSettingEvaluate` delegate that settings contribute through.
* The `OnPlayerControllerChanged` delegate.

Use it for options that should be data-driven and persisted. For one-off reads and writes of `UGameUserSettings` with no setting objects or saving, [`ULimenGraphicSettingsLibrary`](limen-core-api-limen-graphic-settings-library.md) in `LimenCore` is an alternative. Both write the same engine settings, so do not let both own the same option.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenGraphicalSettingsSubsystem`](limen-graphic-settings-api-ulimen-graphical-settings-subsystem.md) | Decides whether it should exist, creates and initializes the settings, attaches the camera modifier, and exposes the two delegates. |
 [`ULimenGraphicalSettingsDeveloperSettings`](limen-graphic-settings-api-ulimen-graphical-settings-developer-settings.md) | `UCLASS(Config="Limen")` object shown in Project Settings as **Limen - Graphic Settings**. It adds `CameraModifierClass`. |
 [`ULimenGraphicalSettingsCameraModifier`](limen-graphic-settings-api-ulimen-graphical-settings-camera-modifier.md) | Collects post-process contributions. See [Post-Process Effects](limen-graphic-settings-system-post-process-effects.md). |
 [`ULimenModularSettingsSubsystem`](limen-modular-settings-api-ulimen-modular-settings-subsystem.md) | External base class. It holds the settings added with `AddItem` and returns them with `GetItem` and `GetItems`. |
 [`ULimenSetting`](limen-modular-settings-api-ulimen-setting.md) | External base class of every setting. |

The developer settings members this module reads:

| Member | Declared in | How this module uses it |
| :--- | :--- | :--- |
| `bUseSubsystem` | External base | The subsystem is created only when this is `true`. |
| `bEnableSavesInEditor` | External base | Returned by `UseStorageInEditor()` in editor builds. |
| `SettingsList` | External base | `TSoftClassPtr<ULimenSetting>` entries. One object is created per non-empty entry. |
| `CameraModifierClass` | This module | `EditAnywhere, Config` soft class. Defaults to `ULimenGraphicalSettingsCameraModifier`. |

<!-- TODO: verify the defaults and config specifiers of bUseSubsystem, bEnableSavesInEditor and SettingsList in ULimenModularSettingsSubsystemDeveloperSettings -->
<!-- TODO: verify the subsystem type of ULimenModularSettingsSubsystem. PlayerControllerChanged matches the ULocalPlayerSubsystem virtual, which suggests a local-player subsystem -->

## Lifecycle & Data Flow

### Initialization

1. **Construction:** The constructor sets `SaveDataName` to `GraphicSettings`.
2. **Creation gate:** `ShouldCreateSubsystem(Outer)` returns `false` if the base class refuses. Otherwise it returns `bUseSubsystem`.
3. **Creating settings:** `LoadDefaultSettingsList()` replaces the base implementation (the `Super` call is commented out). It stores a weak pointer to the developer settings. For each entry in `SettingsList`:
    1. An entry with no path raises `ensureAlways` and is skipped.
    2. The path is logged to `LogLimen`.
    3. The class is loaded with `LoadSynchronous()`. If loading fails, `ensureAlwaysMsgf` reports the path and the entry is skipped.
    4. The class is instantiated with the subsystem as its outer, `check` asserts that the object exists, and `AddItem` adds it.
4. **Initializing settings:** A second loop calls `InitializeSetting(this)` on every `ULimenSetting` item. Because all objects already exist, a setting can find another one with `GetItem` regardless of the order of `SettingsList`.

The settings in this module subscribe to delegates in `SetDefaults()` or `NotifySubsystemInitialized()`.

<!-- TODO: verify when the base class calls LoadDefaultSettingsList, SetDefaults, NotifySubsystemInitialized, and when it loads, applies and saves values -->

### Runtime Execution

When `PlayerControllerChanged(NewPlayerController)` runs:

1. The base implementation runs.
2. A `null` controller returns early.
3. If the controller has no `PlayerCameraManager`, `ensureAlways` fires and no modifier is added.
4. Otherwise, if the developer settings pointer is valid (it is stored by `LoadDefaultSettingsList`) and `CameraModifierClass` is set, the class is loaded synchronously and added with `AddNewCameraModifier`. The result is stored as a weak pointer and bound with `BindSubsystem(this)`. An empty class raises `ensureAlways`.
5. `OnPlayerControllerChanged` is broadcast for every non-null controller, including when step 3 or 4 failed.

Reading, changing, applying, and saving values go through the base classes and `ULimenSetting`.

### Delegates

| Name | Signature | When it fires |
| :--- | :--- | :--- |
| `OnPostProcessSettingEvaluate` | `void(FPostProcessSettings& OutSettings)` | Each time the bound camera modifier runs `ModifyPostProcess`. |
| `OnPlayerControllerChanged` | `void(APlayerController* PlayerController)` | At the end of `PlayerControllerChanged` for a non-null controller. |

Both are native multicast delegates and are not available to Blueprint.

### Editor storage and teardown

In editor builds, `UseStorageInEditor()` returns `bEnableSavesInEditor` and does not consult the base class. The module adds no teardown. It does not remove the camera modifier, restore console variables, or restore `UGameUserSettings`.

## Decoupling & Extension Points

* **Add an option:** Put any `ULimenSetting` subclass in `SettingsList`, including your own.
* **Add a post-process effect:** Bind to `OnPostProcessSettingEvaluate`.
* **Replace the modifier:** Set `CameraModifierClass`, for example to a Blueprint child that configures `BasePostProcessSettings`.
* **Follow the player controller:** Bind to `OnPlayerControllerChanged`.
* **Subclassing:** `ShouldCreateSubsystem`, `PlayerControllerChanged`, `UseStorageInEditor`, and `LoadDefaultSettingsList` are virtual.
* **Disable the feature:** Set `bUseSubsystem` to `false`.

## Limitations & Edge Cases

* A `SettingsList` entry that is empty, or that points to a deleted, renamed, or uncooked class, is skipped with an `ensure`. The option is then missing at runtime, and settings that look for it lose that reaction.
* `CameraModifierClass` is checked only for an empty path. If its path cannot be loaded, no modifier is created and `CastChecked` receives `nullptr`.
* Duplicate entries are not removed.
* Each call to `PlayerControllerChanged` with a camera manager adds a new modifier object. The module does not remove an earlier one.
* The modifier result is passed to `CastChecked`, so a rejected modifier (for example an exclusive-priority conflict) asserts.
* All classes are loaded synchronously.
* The module contains no replication code.

<!-- TODO: verify whether the base class can call PlayerControllerChanged repeatedly for the same camera manager -->

## Related
* [Quick Start: Graphic Settings Subsystem](limen-graphic-settings-quickstart-settings-subsystem.md)
* [Post-Process Effects](limen-graphic-settings-system-post-process-effects.md)
* [Module Overview](limen-graphic-settings-overview.md)
