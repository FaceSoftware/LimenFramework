# ULimenToggleSetting

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "Settings/LimenSelectionSetting.h"` |
 **Inherits** | `ULimenSelectionSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenToggleSetting` specializes a selection setting as enabled and disabled choices. Its constructor adds localized entries for both states and defaults to enabled. Boolean helpers map to the selection API while retaining its pending/applied state and validation rules. The class is directly instantiable and its apply hook intentionally has no external side effect, making it a stored on/off flag unless a derived class adds behavior.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `EnabledEntry` | `FSelectionSettingEntry` | Localized `Enabled` option | Protected `EditAnywhere`, Category `Toggle Setting`, `AllowPrivateAccess=true` | Entry interpreted as enabled. |
| `DisabledEntry` | `FSelectionSettingEntry` | Localized `Disabled` option | Protected `EditAnywhere`, Category `Toggle Setting`, `AllowPrivateAccess=true` | Entry interpreted as disabled. |

## Functions

### `ULimenToggleSetting`
```cpp
ULimenToggleSetting();
```
* **Specifiers:** C++ constructor
* **Behavior:** Constructs localized enabled/disabled options, appends both to `PossibleSelections`, and makes enabled the default.

### `IsEnabled`
```cpp
bool IsEnabled() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen Modular Settings|Settings|Toggle Setting")`
* **Returns:** Whether `GetAppliedValue()` equals `EnabledEntry`; it reports applied state, not pending state.

### `SetNewToggleValue`
```cpp
bool SetNewToggleValue(bool bNewValue);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen Modular Settings|Settings|Toggle Setting")`
* **Parameters:** `bNewValue` — `true` selects enabled; `false` selects disabled.
* **Returns:** Result of inherited ID-based `SetNewValue`, including editability/validity checks.

### Entry description setters
```cpp
void SetEnabledEntryDescription(const FText& InText);
void SetEnabledEntryDescription(const FString& InTextString);
void SetDisabledEntryDescription(const FText& InText);
void SetDisabledEntryDescription(const FString& InTextString);
```
* **Specifiers:** Protected C++ helpers
* **Behavior:** Updates the description on the corresponding member entry. If an entry with the same ID is present in `PossibleSelections`, updates that array entry too and broadcasts `OnSettingPossibleValuesUpdated`. String overloads convert with `FText::FromString`.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(bool bUserRequest) override;
```
* **Specifiers:** Protected C++ override
* **Parameters:** `bUserRequest` — Inherited apply-request context; unused by this implementation.
* **Behavior:** Intentionally does nothing. Applying the setting still updates the base applied state and emits the inherited `OnSettingApplied` event, but this class itself does not change an external game setting.

### `FormatSetting`, `UnFormatSetting`
```cpp
virtual FSelectionSettingEntry FormatSetting(bool bEnabled) const;
virtual bool UnFormatSetting(const FSelectionSettingEntry& Selection) const;
```
* **Specifiers:** Protected C++ virtual helpers
* **Behavior:** `FormatSetting` checks that both configured entries are present in `PossibleSelections`, then returns the enabled or disabled entry for the requested boolean. `UnFormatSetting` checks that the supplied ID exists in `PossibleSelections`, then returns whether it equals `EnabledEntry`. These checks assert when the configuration or input is inconsistent.

## Delegates & Events

Inherited selection delegates are used: accepted pending toggle changes emit `OnSettingUpdated`; successful application emits `OnSettingApplied`.

## Lifecycle & Usage Notes

`IsEnabled()` reports the applied selection, not a pending value staged by `SetNewToggleValue()`. The default apply implementation is a no-op, so applying this class commits the selected flag but does not itself produce any external effect. Description updates notify possible-value listeners only when the corresponding entry is found in `PossibleSelections`.

## Related
* [Setting Types System](limen-modular-settings-system-setting-types.md)
* [ULimenSelectionSetting API](limen-modular-settings-api-ulimen-selection-setting.md)
* [Module Overview](limen-modular-settings-overview.md)