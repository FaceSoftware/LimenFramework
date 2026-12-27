# ULimenWindowModeSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenWindowModeSetting.h"` |
 **Inherits** | `ULimenSelectionSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This setting represents Fullscreen, Windowed Fullscreen, and Windowed modes as selection entries and applies the chosen mode through `UGameUserSettings`. Its `GetAppliedWindowMode` method maps the applied entry ID (or the current/default selection before an apply) to Unreal's `EWindowMode::Type` for related display settings.

The constructor initializes all three option identifiers and enables all three options by default. `SetDefaults` rebuilds the choices from the current `bUse...` flags and configured identifiers, so those properties determine which modes are available when defaults are initialized.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `bUseFullscreen` | `bool` | `true` | `EditAnywhere, Category="Window Mode Setting"` | Includes Fullscreen when true; read while the constructor creates initial choices and again by `SetDefaults`. |
| `FullscreenOptionDisplayId` | `FName` | ID of the Fullscreen entry | `EditAnywhere, Category="Window Mode Setting", meta=(EditCondition="bUseFullscreen")` | Entry ID mapped to `EWindowMode::Fullscreen`. |
| `bUseWindowedFullscreen` | `bool` | `true` | `EditAnywhere, Category="Window Mode Setting"` | Includes Windowed Fullscreen when true; read while the constructor creates initial choices and again by `SetDefaults`. |
| `WindowedFullscreenOptionDisplayId` | `FName` | ID of the Windowed Fullscreen entry | `EditAnywhere, Category="Window Mode Setting", meta=(EditCondition="bUseWindowedFullscreen")` | Entry ID mapped to `EWindowMode::WindowedFullscreen`. |
| `bUseWindowed` | `bool` | `true` | `EditAnywhere, Category="Window Mode Setting"` | Includes Windowed when true; read while the constructor creates initial choices and again by `SetDefaults`. |
| `WindowedOptionDisplayId` | `FName` | ID of the Windowed entry | `EditAnywhere, Category="Window Mode Setting", meta=(EditCondition="bUseWindowed")` | Entry ID mapped to `EWindowMode::Windowed`. |
| `bApplySettingInEditor` | `bool` | `false` | `EditAnywhere, Category="Window Mode Setting"`; `WITH_EDITORONLY_DATA` | Editor-only-data option gating application of the mode in editor builds. |

## Functions

### `ULimenWindowModeSetting`
```cpp
ULimenWindowModeSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets display metadata, creates the three entries and their IDs, sets all three `bUse...` flags true, adds the enabled entries (all three by default), selects the first available entry as default, and sets editor application false when editor-only data is compiled.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Checks that `GEngine` and its game-user-settings object exist, clears the selection list, and adds each enabled mode using its configured display ID. It checks that at least one mode remains and sets the first entry as the default.

### `GetAppliedWindowMode`
```cpp
EWindowMode::Type GetAppliedWindowMode() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Fullscreen, Windowed Fullscreen, or Windowed for the applied entry, falling back to the current or default entry when nothing has been applied yet.
* **Behavior:** Starts with `GetAppliedValue().Id`, falls back to `GetCurrentValue().Id` if that ID is `NAME_None`, then to `DefaultSelectionId` if still unset. It maps the resulting ID to the engine mode; an unrecognized ID triggers `checkNoEntry()` and returns Windowed as the fallback expression.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — apply origin; unused.
* **Returns:** None.
* **Behavior:** Checks engine and game-user-settings availability. In editor builds it applies only when `bApplySettingInEditor` is true; outside editor it unformats the current ID, calls `SetFullscreenMode`, then `ApplySettings(false)`.

### `FormatWindowMode`
```cpp
FName FormatWindowMode(EWindowMode::Type InType) const;
```
* **Specifiers:** C++ only; private helper
* **Parameters:** `InType` — engine window-mode value.
* **Returns:** The corresponding configured selection ID.
* **Behavior:** Maps the three supported modes; an unknown mode triggers `checkNoEntry()` and returns the fullscreen ID as the fallback expression. This helper is declared but not called by the implementation in this module.

### `UnFormatWindowMode`
```cpp
EWindowMode::Type UnFormatWindowMode(const FName& InId) const;
```
* **Specifiers:** C++ only; private helper
* **Parameters:** `InId` — selection entry ID.
* **Returns:** The matching engine window mode.
* **Behavior:** Maps configured IDs to the three engine modes; an unknown ID triggers `checkNoEntry()` and returns Fullscreen as fallback. `ApplySettingImplementation` uses this helper.

## Lifecycle & Usage Notes

Applying changes requires a valid engine settings object. In editor builds, application is disabled by default. `SetDefaults` rebuilds the selection list and asserts if all three `bUse...` flags are false. `GetAppliedWindowMode` can still return a meaningful mode before the first apply by falling back to the pending current selection, then the default selection.

## Related
* [Display Settings](limen-graphic-settings-system-display-settings.md)
* [Resolution API Reference](limen-graphic-settings-api-ulimen-resolution-setting.md)
* [Display Monitor API Reference](limen-graphic-settings-api-ulimen-display-monitor-setting.md)