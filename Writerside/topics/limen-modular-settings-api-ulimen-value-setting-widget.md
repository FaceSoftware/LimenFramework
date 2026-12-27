# ULimenValueSettingWidget

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "UMG/LimenModularSettingsListWidget.h"` |
 **Inherits** | `ULimenSettingWidget` |
 **Reflection** | `UCLASS(Blueprintable)` |

## Purpose & Role

`ULimenValueSettingWidget` is the typed entry-widget base for numeric `ULimenValueSetting` instances. It specializes setting binding with a checked cast and offers a typed accessor so concrete UMG controls can read or update numeric settings without repeating casts.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `BoundSetting` | `TWeakObjectPtr<ULimenValueSetting>` | Unset | Private `UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess="true"))` | Weak typed reference exposed read-only to Blueprint. |

## Functions

### `BindSetting`
```cpp
virtual void BindSetting(ULimenSetting* InSetting) override;
```
* **Specifiers:** C++ override
* **Parameters:** `InSetting` — A numeric setting or null.
* **Behavior:** Casts to `ULimenValueSetting` with `CastChecked` configured for null allowance, stores the typed weak pointer, then delegates subscription and binding notification to `ULimenSettingWidget::BindSetting()`.

### `GetValueSetting`
```cpp
ULimenValueSetting* GetValueSetting() const;
```
* **Specifiers:** Inline C++ accessor
* **Returns:** The weakly referenced numeric setting, or null if no longer valid.

## Lifecycle & Usage Notes

Use this class as the base for a custom numeric entry widget and bind through `BindSetting()` or the settings-list builder. Delegate binding and teardown follow the base class behavior.

## Related
* [Settings Widgets System](limen-modular-settings-system-settings-widgets.md)
* [ULimenSettingWidget API](limen-modular-settings-api-ulimen-setting-widget.md)
* [ULimenValueSetting API](limen-modular-settings-api-ulimen-value-setting.md)