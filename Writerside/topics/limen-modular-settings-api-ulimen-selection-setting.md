# ULimenSelectionSetting

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "Settings/LimenSelectionSetting.h"` |
 **Inherits** | `ULimenSetting`, `Limen::ModularSettings::TLimenSettingInterface<FSelectionSettingEntry>` |
 **Reflection** | `UCLASS(Abstract, Blueprintable, BlueprintType)` |

## Purpose & Role

`ULimenSelectionSetting` models a choice among configured `FSelectionSettingEntry` options. It stores current and applied choice identifiers separately, validates changes against available options, and raises base notifications. A concrete subclass supplies the behavior that applies the choice to the game or another target.

`PossibleSelections` and `DefaultSelectionId` define valid/default options. `PostDataLoaded()` reconciles saved applied state with those options, falling back to default on a missing entry, and applies the resulting selection only when `CanEdit()` is true.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `PossibleSelections` | `TArray<FSelectionSettingEntry>` | Empty | Protected `EditAnywhere`, Category `Selection Setting` | Valid choices; membership is checked by entry ID. |
| `DefaultSelectionId` | `FName` | `DefaultSelection` | Protected `EditAnywhere`, Category `Selection Setting` | Identifier staged when resetting the setting. |
| `AppliedSelection` | `FName` | Default-constructed | Private `SaveGame` | Last applied selection ID, persisted with the setting. |
| `CurrentSelection` | `FName` | Default-constructed | Private C++ member | Pending selection ID. |

## Functions

### `ULimenSelectionSetting`
```cpp
ULimenSelectionSetting();
```
* **Specifiers:** C++ constructor
* **Behavior:** Sets default selection ID to `DefaultSelection`; does not populate any options.

### `SetNewValue`
```cpp
bool SetNewValue(const FName& ValueId);
virtual bool SetNewValue(const FSelectionSettingEntry& NewValue) override final;
```
* **Specifiers:** Entry overload is `UFUNCTION(BlueprintCallable, Category = "Limen Modular Settings|Settings|Selection Setting")`; ID overload is C++ only.
* **Parameters:** The ID overload takes an option ID; the entry overload takes a candidate choice.
* **Returns:** `true` if editable and the candidate ID exists in `PossibleSelections`; otherwise `false`.
* **Behavior:** ID overload creates an ID-only entry and forwards it. Entry overload logs and makes no state change on rejection; on success sets `CurrentSelection`, marks it unapplied, and broadcasts `OnSettingUpdated`.

### `IsValueValid`
```cpp
virtual bool IsValueValid(const FSelectionSettingEntry& Test) override final;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen Modular Settings|Settings|Selection Setting")`
* **Returns:** Whether `PossibleSelections` contains an entry with the same ID.

### `GetSettingValues`
```cpp
virtual const TArray<FSelectionSettingEntry>& GetSettingValues() const & override final;
```
* **Specifiers:** Blueprint-callable final override
* **Returns:** Const reference to `PossibleSelections`.

### `GetCurrentValue`, `GetAppliedValue`
```cpp
virtual FSelectionSettingEntry GetCurrentValue() const override final;
virtual FSelectionSettingEntry GetAppliedValue() const override final;
```
* **Specifiers:** Blueprint-callable final overrides
* **Returns:** An ID-only entry constructed from `CurrentSelection` or `AppliedSelection`; display/description are not copied.

### `PostDataLoaded`
```cpp
virtual void PostDataLoaded() override;
```
* **Specifiers:** C++ storage callback override
* **Behavior:** Calls the base callback and looks up `AppliedSelection` in `PossibleSelections`. If no option matches, logs an error and stages the configured default. If a match exists, copies its ID to `CurrentSelection`, marks the setting unapplied, and broadcasts `OnSettingUpdated`. It calls `ApplySetting()` only when `CanEdit()` is true; a non-editable setting retains the restored/default current value without pushing it to the target.

### `StoreAppliedValueFromCurrentValue`, `SetDefaultValueImplementation`
```cpp
virtual void StoreAppliedValueFromCurrentValue() override final;
virtual void SetDefaultValueImplementation() override;
```
* **Specifiers:** Protected C++ overrides
* **Behavior:** Copies `CurrentSelection` into `AppliedSelection`, or sets current to `DefaultSelectionId` respectively.

## Delegates & Events

Inherited `OnSettingUpdated` fires after an accepted pending choice; `OnSettingApplied` fires after apply and applied-ID storage. `OnSettingPossibleValuesUpdated` is available but not automatically broadcast when `PossibleSelections` changes.

## Lifecycle & Usage Notes

Populate `PossibleSelections` and set `DefaultSelectionId` in the derived class before subsystem initialization. A loaded ID absent from current options triggers a default reset; that value is applied only if `CanEdit()` is true. `SetNewValue()` changes pending state only; call `ApplySetting()` to enact it.

## Related
* [Setting Types System](limen-modular-settings-system-setting-types.md)
* [Quick Start: Setting Types](limen-modular-settings-quickstart-setting-types.md)
* [FSelectionSettingEntry API](limen-modular-settings-api-f-selection-setting-entry.md)