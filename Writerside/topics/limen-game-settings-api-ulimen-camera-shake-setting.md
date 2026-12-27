# ULimenCameraShakeSetting

 | |
 :--- | :--- |
 **Module** | `LimenGameSettings` |
 **Header** | `#include "Settings/LimenCameraShakeSetting.h"` |
 **Inherits** | `ULimenToggleSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenCameraShakeSetting` is a toggle setting that enables or disables the camera-shake modifier on the current player's camera manager. Its constructor supplies the user-facing label and enabled/disabled descriptions, and selects Unreal's `UCameraModifier_CameraShake` class by default. The modifier class is exposed as an editable property so a derived or configured setting can target a different camera modifier class.

The setting operates through its owning modular settings subsystem to find the current player controller. It does not create a camera manager or modifier: if the owner, player controller, camera manager, or matching modifier is unavailable, applying the setting returns without changing anything.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `CameraShakeModifierClass` | `TSubclassOf<UCameraModifier>` | `UCameraModifier_CameraShake::StaticClass()` | `EditAnywhere, Category="Camera Shake Setting"`; protected | Class used to find the modifier on the current player's camera manager. The implementation checks this class, then calls `FindCameraModifierByClass` with it; it does not create the modifier. |

## Functions

### `ULimenCameraShakeSetting`

```cpp
ULimenCameraShakeSetting();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets the inherited development identifier to `setting_camerashakes`, category to `Gameplay`, display name to `Camera Shakes`, and description to `Whether or not to play camera shakes.` It also sets the enabled and disabled entry descriptions and assigns `UCameraModifier_CameraShake::StaticClass()` to `CameraShakeModifierClass`.

### `ApplySettingImplementation`

```cpp
virtual void ApplySettingImplementation(bool bUserRequest = false) override;
```
* **Specifiers:** C++ only; protected override.
* **Parameters:**
  * `bUserRequest` — Optional request-origin flag, defaulting to `false`; the implementation does not inspect it.
* **Returns:** Nothing.
* **Behavior:** Checks that `CameraShakeModifierClass` is non-null, then returns if there is no owning modular settings subsystem, current player controller, or player camera manager. It searches that manager for a modifier of the configured class and returns if none is present. If found, it calls `EnableModifier()` when `UnFormatSetting(GetCurrentValue())` is true; otherwise it calls `DisableModifier(true)`. The method does not call the superclass implementation.

## Delegates & Events

This class declares no delegates or events.

## Lifecycle & Usage Notes

This is a setting object intended to be created and initialized as part of the settings subsystem's configured setting list. Applying it affects only the current player controller's already-present camera modifier; it does not instantiate one. The owner and player-camera chain must be available when application occurs. The request-origin argument has no effect in this implementation.

## Related

* [Camera Shakes](limen-game-settings-system-camera-shake.md)
* [Quick Start: Camera Shakes](limen-game-settings-quickstart-camera-shake.md)
* [Module Overview](limen-game-settings-overview.md)