# ULimenSelectionSettingWidget

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "UMG/LimenModularSettingsListWidget.h"` |
 **Inherits** | `ULimenSettingWidget` |
 **Reflection** | `UCLASS(Blueprintable)` |

## Purpose & Role

`ULimenSelectionSettingWidget` is the typed entry-widget base for `ULimenSelectionSetting` instances. It specializes setting binding with a checked cast and provides a typed accessor to the selection options and current value for derived UI controls.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `BoundSetting` | `TWeakObjectPtr<ULimenSelectionSetting>` | Unset | Private `UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess="true"))` | Weak typed reference exposed read-only to Blueprint. |

## Functions

### `BindSetting`
```cpp
virtual void BindSetting(ULimenSetting* InSetting) override;
```
* **Specifiers:** C++ override
* **Parameters:** `InSetting` — A selection setting or null.
* **Behavior:** Casts to `ULimenSelectionSetting` with `CastChecked` configured for null allowance, stores the typed weak pointer, then delegates event subscription and bind notification to `ULimenSettingWidget::BindSetting()`.

### `GetSelectionSetting`
```cpp
ULimenSelectionSetting* GetSelectionSetting() const;
```
* **Specifiers:** Inline C++ accessor
* **Returns:** The weakly referenced selection setting, or null if no longer valid.

## Lifecycle & Usage Notes

Use as a base for custom selection-entry widgets. The normal settings-list path calls `BindSetting()` and receives the base class's delegate subscriptions; optional direct self-binding follows the base class caveat.

## Related
* [Settings Widgets System](limen-modular-settings-system-settings-widgets.md)
* [ULimenSettingWidget API](limen-modular-settings-api-ulimen-setting-widget.md)
* [ULimenSelectionSetting API](limen-modular-settings-api-ulimen-selection-setting.md)