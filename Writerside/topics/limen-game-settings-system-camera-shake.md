# Camera Shakes

 | |
 :--- | :--- |
 **Module** | `LimenGameSettings` |
 **Entry Point** | `ULimenCameraShakeSetting`, created by `ULimenGameSettingsSubsystem` |
 **Dependencies** | `LimenModularSettings`, `Core`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

Camera shake can cause discomfort, so games commonly let players turn it off. `ULimenCameraShakeSetting` does this in one place by enabling or disabling the camera modifier that drives shakes. Gameplay code that starts shakes does not have to check the preference.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenCameraShakeSetting`](limen-game-settings-api-ulimen-camera-shake-setting.md) | Toggle that controls the camera-shake modifier. |
 [`ULimenToggleSetting`](limen-modular-settings-api-ulimen-toggle-setting.md) | Base class from `LimenModularSettings` with the enabled and disabled entries. |
 [`ULimenModularSettingsSubsystem`](limen-modular-settings-api-ulimen-modular-settings-subsystem.md) | Owner that supplies the current player controller. |
 `APlayerCameraManager` | Engine object that holds the camera modifiers. |
 `UCameraModifier_CameraShake` | Default value of `CameraShakeModifierClass`. |

Display metadata set by the constructor:

 Field | Value |
 :--- | :--- |
 `DevelopmentName` | `setting_camerashakes` |
 `Category` | `Gameplay` |
 `DisplayName` | `Camera Shakes` |
 `Description` | `Whether or not to play camera shakes.` |
 Enabled entry description | `Enables camera shakes globally.` |
 Disabled entry description | `Disables camera shakes globally.` |

`CameraShakeModifierClass` is a protected `TSubclassOf<UCameraModifier>` declared `UPROPERTY(EditAnywhere, Category="Camera Shake Setting")`.

## Lifecycle & Data Flow

### 1. Initialization

The constructor sets the metadata and assigns `UCameraModifier_CameraShake::StaticClass()` to `CameraShakeModifierClass`. The subsystem then creates and initializes the setting from `SettingsList`.

<!-- TODO: verify the toggle's default value (ULimenToggleSetting) and whether InitializeSetting applies it. -->

### 2. Runtime Execution: `ApplySettingImplementation()`

1. `check` asserts that `CameraShakeModifierClass` is set.
2. Gets the owner subsystem. Returns if there is none.
3. Gets `GetCurrentPlayerController()`. Returns if there is no controller or no `PlayerCameraManager`.
4. Looks up the modifier with `FindCameraModifierByClass(CameraShakeModifierClass)`. Returns if none is found.
5. If the current value unformats to `true`, calls `EnableModifier()`. Otherwise calls `DisableModifier(true)`, which disables it immediately.

All early returns are silent. The override ignores `bUserRequest` and does not call `Super`.

### 3. Teardown

The setting holds no reference to the controller or modifier and has nothing to release. The enabled state lives on the modifier instance.

## Decoupling & Extension Points

* Subclass the setting and assign another `CameraShakeModifierClass` if your camera manager uses its own shake modifier.
* Override `ApplySettingImplementation()` to affect additional effects.
* List the subclass in `SettingsList` in place of the original.

## Limitations & Edge Cases

* The setting changes an existing modifier. It does not add one to the camera manager.
* A new player controller or camera manager, for example after map travel, has its own modifier instance. This class does not watch for that, so the setting must be applied again.
<!-- TODO: verify whether LimenModularSettings reapplies settings after map travel or possession changes. -->
* Only the controller returned by `GetCurrentPlayerController()` is affected, which matters for split screen.
* The class lookup is performed by the engine. A modifier that is a subclass of the configured class may not be matched, so configure the exact class in use.
<!-- TODO: verify the exact-class matching of APlayerCameraManager::FindCameraModifierByClass for the targeted engine version. -->
* Shakes that are not produced by the configured modifier are unaffected.
* The change is local to the camera manager that was found. This class adds no replication or RPCs.

## Related

* [Quick Start: Camera Shakes](limen-game-settings-quickstart-camera-shake.md)
* [Module Overview](limen-game-settings-overview.md)
