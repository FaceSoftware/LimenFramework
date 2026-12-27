# ULimenRayTracedShadowsSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenRayTracedShadowsSetting.h"` |
 **Inherits** | `ULimenToggleSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This toggle setting controls the ray-traced-shadow configuration through console variables. It initializes its default enabled state from platform ray-tracing support, listens for the general ray-tracing setting's applied event, mirrors that setting's enabled state, and disables editing when ray tracing is off.

The implementation applies a mode-specific console setting that writes `r.MegaLights.Allowed`. The handler and editability gate are kept separate from the inherited toggle state so the setting can synchronize with the related ray-tracing option.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `SettingCVars` | `TArray<Limen::ModularSettings::FConsoleSettingPtr>` | Empty until `SetDefaults` | C++ private member | Handles for enabled/disabled console-variable states. |
| `bCanEditOverride` | `bool` | `true` in constructor; updated after ray tracing applies | C++ private member | Additional editability gate checked by `CanEdit`. |

## Functions

### `ULimenRayTracedShadowsSetting`
```cpp
ULimenRayTracedShadowsSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets development name `setting_rtshadows`, category `Ray-Tracing`, display name and description, initializes the editability override to true, and selects Enabled by default when ray tracing is supported, otherwise Disabled.

### `CanEdit`
```cpp
virtual bool CanEdit() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The base toggle editability result and `bCanEditOverride` combined.
* **Behavior:** Prevents edits when the related ray-tracing state disables this setting.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base implementation, selects a platform-dependent default, obtains the owner's ray-tracing setting and binds `RayTracingSettingApplied` if available. It then builds the enabled and disabled CVar mappings, both targeting `r.MegaLights.Allowed` with true and false respectively.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — apply origin; unused.
* **Returns:** None.
* **Behavior:** Finds the CVar handle named for the current selection ID, checks that the lookup succeeded, and applies its console variables.

### `RayTracingSettingApplied`
```cpp
void RayTracingSettingApplied(const ULimenSetting* Setting);
```
* **Specifiers:** C++ only; private callback
* **Parameters:** `Setting` — expected to be the related `ULimenRayTracingSetting`.
* **Returns:** None.
* **Behavior:** Temporarily allows internal changes, checked-casts the callback argument to `ULimenRayTracingSetting`, sets the toggle to match its enabled state, applies that value without a user request, then sets `bCanEditOverride` to the ray-tracing enabled state and broadcasts `OnSettingEditableStateChanged(this)`.

## Lifecycle & Usage Notes

`SetDefaults` assumes the owner graphical-settings subsystem exists while querying for the related ray-tracing setting; the listener itself is installed only if that setting is present. The handler uses `CastChecked`, so an event with an unexpected setting object fails a check. Initial support detection uses `GRHIGlobals.RayTracing.Supported`; subsequent editability follows whether the general setting is enabled.

<!-- BUG: SetDefaults dereferences the owner graphical-settings subsystem without checking that it exists. -->

## Related
* [Lighting and Ray Tracing](limen-graphic-settings-system-lighting-and-ray-tracing.md)
* [Ray Tracing API Reference](limen-graphic-settings-api-ulimen-ray-tracing-setting.md)