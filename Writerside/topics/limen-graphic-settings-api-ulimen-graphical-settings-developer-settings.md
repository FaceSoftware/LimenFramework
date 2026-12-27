# ULimenGraphicalSettingsDeveloperSettings

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Developer/LimenGraphicalSettingsDeveloperSettings.h"` |
 **Inherits** | `ULimenModularSettingsSubsystemDeveloperSettings` |
 **Reflection** | `UCLASS(Config="Limen")` |

## Purpose & Role

This project developer-settings type configures the graphical settings subsystem. It selects the camera-modifier class used by the subsystem when a player controller is associated. It also inherits the modular-settings configuration used by the subsystem, including its setting-class list and subsystem/save switches; those inherited members are not declared by this type.

The module sets the config section label and initial modifier class in its constructor. The soft class property permits a project to select a compatible modifier in settings without hard-loading the class until the subsystem needs it.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `CameraModifierClass` | `TSoftClassPtr<ULimenGraphicalSettingsCameraModifier>` | `ULimenGraphicalSettingsCameraModifier::StaticClass()` | `EditAnywhere, Config, Category="Graphical Settings"` | Soft class reference loaded synchronously by the subsystem when it creates a camera modifier. It must resolve to a class compatible with `ULimenGraphicalSettingsCameraModifier`. |

## Functions

### `ULimenGraphicalSettingsDeveloperSettings`
```cpp
ULimenGraphicalSettingsDeveloperSettings();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets the inherited settings section name to `Limen - Graphic Settings` and initializes `CameraModifierClass` to the module's camera modifier class.

## Lifecycle & Usage Notes

This is configuration rather than a runtime object that game code should instantiate. The subsystem obtains its default object to decide whether it should exist, to read configured setting classes, and to load the camera modifier class. The class uses the `Limen` config namespace. The modifier class is a soft reference, but runtime controller association calls `LoadSynchronous()` before adding it.

## Related
* [Graphic Settings Subsystem](limen-graphic-settings-system-settings-subsystem.md)
* [Camera Modifier API Reference](limen-graphic-settings-api-ulimen-graphical-settings-camera-modifier.md)