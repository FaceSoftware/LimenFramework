# ULimenScreenPercentageSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenScreenPercentageSetting.h"` |
 **Inherits** | `ULimenValueSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This scalar setting applies the render screen percentage through the `r.ScreenPercentage` console variable. Its built-in range is 50–100, and its default is 90. The setting creates and retains a typed console-setting handle during default initialization, then adds the current selected value and applies the CVar when the setting is applied.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `ScreenPercentageSetting` | `Limen::ModularSettings::TConsoleSettingPtr<float>` | Empty until `SetDefaults` | C++ private member | Handle named `ScreenPercentage`, used to assign `r.ScreenPercentage` and apply the CVar. |

## Functions

### `ULimenScreenPercentageSetting`
```cpp
ULimenScreenPercentageSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets development name `setting_screenpercentage`, category `Display`, display name `Screen Percentage`, empty description, and zero displayed decimals.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base implementation, appends 50 and 100 to `ValueRange`, sets `DefaultSettingValue=90.f`, and creates the console-setting handle named `ScreenPercentage`.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — apply origin; unused.
* **Returns:** None.
* **Behavior:** Adds the current selected value to the handle for `r.ScreenPercentage` and applies its CVar assignments.

## Lifecycle & Usage Notes

The handle is created in `SetDefaults`; applying before that initialization would leave it unavailable. The value written is `GetCurrentValue()`, while the setting's framework controls when the selected value becomes current/applied.

## Related
* [Display Settings](limen-graphic-settings-system-display-settings.md)
* [Module Overview](limen-graphic-settings-overview.md)