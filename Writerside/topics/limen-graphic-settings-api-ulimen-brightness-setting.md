# ULimenBrightnessSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenBrightnessSetting.h"` |
 **Inherits** | `ULimenSetting`, `Limen::ModularSettings::TLimenSettingInterface<FUserBrightnessData>` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This setting stores a user-selected high-tone and low-tone brightness payload and contributes those values to the active camera post-process settings. It registers a callback with `ULimenGraphicalSettingsSubsystem` during `SetDefaults`; that callback writes the applied high-tone value to highlight color gain and the low-tone value to shadow color gain.

The setting keeps current, applied, and configurable default payloads separately. `PostDataLoaded` restores current state from the saved applied state. The setting interface's value enumeration is deliberately empty because this is a continuous/two-channel value rather than a fixed selection list.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `DefaultValue` | `FUserBrightnessData` | Default-constructed data (`1.f` tone values; limits `(0.5, 2)` and `(0, 1.5)`) | `EditAnywhere, Category="Brightness Setting"` | Protected reset payload copied to `CurrentValue` by `SetDefaultValueImplementation`. |
| `AppliedValue` | `FUserBrightnessData` | Default-constructed data | `SaveGame` | Private persisted payload representing the values recorded as applied; the post-process callback reads this member. |
| `CurrentValue` | `FUserBrightnessData` | Default-constructed data | C++ member | Private user-selected payload. It is returned by `GetCurrentValue`, and copied to `AppliedValue` by `StoreAppliedValueFromCurrentValue`. |

## Functions

### `ULimenBrightnessSetting`
```cpp
ULimenBrightnessSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets the development name to `setting_brightness`, category to `Display`, display name to `Brightness`, and description to `Adjust display brightness`.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base implementation and, when an owning graphical-settings subsystem is available, registers `PostProcessSettingEvaluate` on its `OnPostProcessSettingEvaluate` delegate.

### `SetNewValue`
```cpp
virtual bool SetNewValue(const FUserBrightnessData& NewValue) override;
```
* **Specifiers:** C++ only; implements `TLimenSettingInterface<FUserBrightnessData>`
* **Parameters:** `NewValue` — proposed high/low tone value payload.
* **Returns:** `false` if editing is disallowed or the payload is invalid; otherwise stores it, broadcasts `OnSettingUpdated(this)`, and returns `true`.
* **Behavior:** Rejects the payload when `CanEdit()` is false or `IsValueValid(NewValue)` is false. A valid accepted payload replaces `CurrentValue` and broadcasts `OnSettingUpdated`.

### `IsValueValid`
```cpp
virtual bool IsValueValid(const FUserBrightnessData& Test) override;
```
* **Specifiers:** C++ only
* **Parameters:** `Test` — payload to check.
* **Returns:** `true` only if both tone values are finite and each lies within the corresponding limits in this setting's `DefaultValue`.
* **Behavior:** Checks finiteness, then compares `HighToneValue` against `DefaultValue.HighToneLimits` and `LowToneValue` against `DefaultValue.LowToneLimits`. The limit vectors on the proposed `Test` payload are not used for validation.

### `GetSettingValues`
```cpp
virtual const TArray<FUserBrightnessData>& GetSettingValues() const & override final;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A reference to a static, empty array.
* **Behavior:** Indicates that this value-based setting does not enumerate discrete choices.

### `GetCurrentValue`
```cpp
virtual FUserBrightnessData GetCurrentValue() const override final;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A copy of `CurrentValue`.
* **Behavior:** Reads the currently selected payload.

### `GetAppliedValue`
```cpp
virtual FUserBrightnessData GetAppliedValue() const override final;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A copy of `AppliedValue`.
* **Behavior:** Reads the payload tracked as applied.

### `PostDataLoaded`
```cpp
virtual void PostDataLoaded() override final;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Copies `AppliedValue` to `CurrentValue`, then calls the base implementation.

### `StoreAppliedValueFromCurrentValue`
```cpp
virtual void StoreAppliedValueFromCurrentValue() override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Copies `CurrentValue` to `AppliedValue` without calling the base implementation.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(const bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — whether the apply originated from a user request; unused by this implementation.
* **Returns:** None.
* **Behavior:** Empty; the setting affects rendering through its registered post-process callback rather than directly applying engine settings here.

### `SetDefaultValueImplementation`
```cpp
virtual void SetDefaultValueImplementation() override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Copies `DefaultValue` to `CurrentValue` without calling the base implementation.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnSettingUpdated` (inherited) | `OnSettingUpdated(this)` | Broadcast by this class after `SetNewValue` accepts a payload. |

## Lifecycle & Usage Notes

`SetDefaults` registers a UObject-bound callback with the owning subsystem; the callback writes `AppliedValue` into `ColorGainHighlights.W` and `ColorGainShadows.W` and enables the matching override flags. Validation uses the limits in `DefaultValue`, so changing limits only on a proposed `FUserBrightnessData` payload does not change the accepted range.

## Related
* [Post-Process Effects](limen-graphic-settings-system-post-process-effects.md)
* [Brightness Data API Reference](limen-graphic-settings-api-f-user-brightness-data.md)