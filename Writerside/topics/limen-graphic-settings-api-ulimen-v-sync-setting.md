# ULimenVSyncSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenVSyncSetting.h"` |
 **Inherits** | `ULimenToggleSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This toggle setting synchronizes frame presentation with the display refresh rate by setting the engine's VSync option through `UGameUserSettings`. It relies on inherited toggle-entry conversion and does not declare a separate value range or CVar handle.

## Properties

This class declares no public or protected data properties of its own.

## Functions

### `ULimenVSyncSetting`
```cpp
ULimenVSyncSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets development name `setting_vsync`, category `Display`, display name `VSync`, and the description explaining synchronization with refresh rate.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — apply origin; unused.
* **Returns:** None.
* **Behavior:** Checks that `GEngine` and its game-user-settings object exist, converts `GetCurrentValue()` with inherited `UnFormatSetting`, passes the result to `SetVSyncEnabled`, and calls `ApplySettings(true)`.

## Lifecycle & Usage Notes

Application requires a valid `GEngine` and `UGameUserSettings`; either missing object triggers a check. The implementation uses the current toggle selection and calls the engine settings apply path with `bCheckForCommandLineOverrides=true`.

## Related
* [Display Settings](limen-graphic-settings-system-display-settings.md)
* [Module Overview](limen-graphic-settings-overview.md)