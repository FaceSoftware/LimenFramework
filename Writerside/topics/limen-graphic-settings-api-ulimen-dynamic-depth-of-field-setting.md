# ULimenDynamicDepthOfFieldSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenDynamicDepthOfFieldSetting.h"` |
 **Inherits** | `ULimenToggleSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This toggle setting requests dynamic depth of field on the current player's `ULimenCameraComponent`. Unlike post-process settings that contribute through the camera modifier, this setting applies directly to the camera component belonging to the subsystem's current player-controller pawn.

It declares no additional configuration fields; its enabled and disabled selection entries and common toggle behavior come from its base setting. It asks to be reapplied when the pawn changes so the new pawn's camera component receives the state.

## Properties

This class declares no public or protected data properties of its own.

## Functions

### `ULimenDynamicDepthOfFieldSetting`
```cpp
ULimenDynamicDepthOfFieldSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets development name `setting_ddof`, category `Post Process FX`, display name `Depth of Field`, the description, and enabled/disabled descriptions.

### `ShouldReApplyOnPawnChange`
```cpp
virtual bool ShouldReApplyOnPawnChange() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Always `true`.
* **Behavior:** Requests reapplication when the active pawn changes; does not call the base implementation.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(const bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — whether this apply came from a user request; unused.
* **Returns:** None.
* **Behavior:** Gets the current player-controller pawn from the owner subsystem. Returns without action if there is no pawn or if it has no `ULimenCameraComponent`; otherwise calls `SetDynamicDOFEnabled` with whether the current selection equals `EnabledEntry`.

## Lifecycle & Usage Notes

The setting operates on the pawn currently associated with the subsystem and silently returns when the pawn or camera component is unavailable. It calls `SetDynamicDOFEnabled` with the current enabled state; whether the camera component consumes that flag is not established by this module's implementation.

<!-- TODO: verify whether ULimenCameraComponent consumes the dynamic depth-of-field flag. -->

## Related
* [Post-Process Effects](limen-graphic-settings-system-post-process-effects.md)
* [Graphic Settings Subsystem API Reference](limen-graphic-settings-api-ulimen-graphical-settings-subsystem.md)