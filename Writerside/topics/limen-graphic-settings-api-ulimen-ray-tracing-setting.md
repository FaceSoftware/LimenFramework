# ULimenRayTracingSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenRayTracingSetting.h"` |
 **Inherits** | `ULimenToggleSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This toggle setting enables or disables general ray tracing. It is editable only when the runtime RHI reports ray-tracing support, chooses an initial toggle state from that support, and applies `r.RayTracing` using the selected enabled/disabled entry.

Other settings, including hardware ray tracing and ray-traced shadows, observe its applied events to synchronize availability or values.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `SettingsCVars` | `TArray<Limen::ModularSettings::FConsoleSettingPtr>` | Empty until `SetDefaults` | C++ private member | Console-setting handles corresponding to the enabled and disabled selection IDs. |

## Functions

### `ULimenRayTracingSetting`
```cpp
ULimenRayTracingSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets development name `setting_rt` and Ray-Tracing display metadata, sets enabled/disabled descriptions, and chooses the default entry based on `GRHIGlobals.RayTracing.Supported`.

### `CanEdit`
```cpp
virtual bool CanEdit() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `true` only if the base setting permits edits and the RHI reports ray tracing as supported.
* **Behavior:** Adds the platform support requirement to inherited editability.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls `ULimenSelectionSetting::SetDefaults`, creates enabled and disabled CVar handles for `r.RayTracing` values true and false, then selects the platform-dependent default again.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — apply origin; unused.
* **Returns:** None.
* **Behavior:** Finds the console-setting handle whose name matches the current selection ID, checks that it exists, and applies its CVar assignments.

## Lifecycle & Usage Notes

The setting's support check is based on `GRHIGlobals.RayTracing.Supported`; unsupported platforms default to Disabled and cannot edit the setting. Related settings receive applied notifications only through the inherited event machinery.

## Related
* [Lighting and Ray Tracing](limen-graphic-settings-system-lighting-and-ray-tracing.md)
* [Hardware Ray Tracing API Reference](limen-graphic-settings-api-ulimen-hardware-ray-tracing-setting.md)
* [Ray-Traced Shadows API Reference](limen-graphic-settings-api-ulimen-ray-traced-shadows-setting.md)