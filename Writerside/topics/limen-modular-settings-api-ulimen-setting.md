# ULimenSetting

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "Settings/LimenSetting.h"` |
 **Inherits** | `ULimenStorageItem`, `Limen::ModularSettings::FLimenSettingInterface` |
 **Reflection** | `UCLASS(Abstract, NotBlueprintable, BlueprintType)` |

## Purpose & Role

`ULimenSetting` is the abstract base for a user-adjustable option. It owns common initialization, subsystem ownership, editability, applied/unapplied state, notifications, and storage-load gating. Concrete settings implement value-specific apply, default, and applied-state transfer hooks; the subsystem creates and manages instances.

Initialization is one-shot: it records its owner, calls `SetDefaults()` and `SetDefaultValue()`, applies that default, then permits storage loading. `PostDataLoaded()` closes that load gate after the storage callback.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnSettingPossibleValuesUpdated` | `FSettingUpdated` | Empty | Public C++ member | Announces changes to available values; the base class does not broadcast it. |
| `OnSettingUpdated` | `FSettingUpdated` | Empty | Public C++ member | Announces a pending/current-value change; derived setters or `SetDefaultValue()` broadcast it. |
| `OnSettingApplied` | `FSettingUpdated` | Empty | Public C++ member | Broadcast after apply and applied-state storage succeed. |
| `OnSettingEditableStateChanged` | `FSettingUpdated` | Empty | Public C++ member | Announces editability changes; derived code must broadcast when appropriate. |
| `InvalidSelectionApplyAttemptMessage` | `TCHAR[]` | Diagnostic text constant | `static constexpr` | Shared diagnostic message for an invalid selection apply attempt. |
| `Description` | `FText` | Constructor placeholder | Protected `EditAnywhere`, Category `Setting` | Localized description exposed by `GetDescription()`. |
| `OwnerSubsystem` | `TWeakObjectPtr<ULimenModularSettingsSubsystem>` | Unset | Private C++ member | Non-owning reference to the managing subsystem. |
| `bHasInitialized` | `bool` | `false` | Private C++ member | Prevents initialization from executing twice. |
| `bShouldLoadData` | `bool` | `false` | Private C++ member | Additional load eligibility set after initial application and cleared in `PostDataLoaded()`. |
| `bIsApplied` | `bool` | `false` | Private C++ member | Tracks whether current and last-applied values are synchronized. |

## Functions

### `ULimenSetting`
```cpp
ULimenSetting();
```
* **Specifiers:** C++ constructor
* **Behavior:** Sets storage-item development name, category, display name, placeholder description, and lifecycle flags.

### `InitializeSetting`
```cpp
void InitializeSetting(ULimenModularSettingsSubsystem* InOwnerSubsystem);
```
* **Specifiers:** C++ only
* **Parameters:** `InOwnerSubsystem` — Required owning subsystem; checked non-null on the first call.
* **Behavior:** Returns if already initialized. Otherwise records its owner, initializes derived defaults, sets the current default, applies it, then marks the instance initialized and eligible for saved-data loading.

### `NotifySubsystemInitialized`
```cpp
virtual void NotifySubsystemInitialized(ULimenModularSettingsSubsystem* ModularSettingsSubsystem);
```
* **Specifiers:** C++ virtual hook
* **Parameters:** `ModularSettingsSubsystem` — The subsystem after its managed settings have been initialized.
* **Behavior:** Empty in the base; override for cross-setting bindings or work requiring all settings to exist.

### `GetOwnerSubsystem`
```cpp
template<typename SubsystemClass = ULimenModularSettingsSubsystem>
SubsystemClass* GetOwnerSubsystem() const;
```
* **Specifiers:** C++ template; `SubsystemClass` must derive from `ULimenModularSettingsSubsystem`.
* **Returns:** Checked cast of the stored weak owner pointer.
* **Behavior:** Uses `CastChecked`; this is not a nullable lookup and requires a valid owner and compatible requested type.

### `GetDescription`
```cpp
const FText& GetDescription() const;
```
* **Specifiers:** C++ only
* **Returns:** Const reference to `Description`.

### Delegate accessors
```cpp
FSettingUpdated& GetOnSettingPossibleValuesUpdated() &;
FSettingUpdated& GetOnSettingUpdated() &;
FSettingUpdated& GetOnSettingApplied() &;
FSettingUpdated& GetOnSettingEditableStateChanged() &;
```
* **Specifiers:** C++ final overrides of `FLimenSettingInterface`; lvalue-qualified.
* **Returns:** Mutable reference to the corresponding public delegate member.

### `CanEdit`
```cpp
virtual bool CanEdit() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen Modular Settings|Settings")`
* **Returns:** `true` in the base; derived types may restrict editing.

### Reapply policy
```cpp
virtual bool ShouldReApplyOnPlayerControllerChange() const;
virtual bool ShouldReApplyOnPawnChange() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen Modular Settings|Settings")`
* **Returns:** Both return `false` in the base. The subsystem consults them after controller and pawn changes.

### `ApplySetting`
```cpp
virtual void ApplySetting(bool bUserRequest = false);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen Modular Settings|Settings")`, final override
* **Parameters:** `bUserRequest` — Passed to the derived apply hook to distinguish a user request.
* **Behavior:** Calls `ApplySettingImplementation`, copies current state to applied state, marks applied, broadcasts `OnSettingApplied`, then logs. Derived code must make the operation valid before this method is called.

### `IsApplied`
```cpp
virtual bool IsApplied() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen Modular Settings|Settings")`, final override
* **Returns:** Current `bIsApplied` state.

### `SetDefaults`
```cpp
virtual void SetDefaults();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen Modular Settings|Settings")`
* **Behavior:** Empty optional base hook; derived types initialize their range/options metadata.

### `SetDefaultValue`
```cpp
virtual void SetDefaultValue();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen Modular Settings|Settings")`, final override
* **Behavior:** Calls the derived default hook, marks unapplied, and broadcasts `OnSettingUpdated`; it does not apply the new value.

### `PostDataLoaded`, `ShouldLoadData`
```cpp
virtual void PostDataLoaded();
virtual bool ShouldLoadData() const;
```
* **Specifiers:** C++ storage-item overrides
* **Behavior:** `PostDataLoaded()` clears the setting's additional load gate. `ShouldLoadData()` first honors the superclass storage eligibility, then returns `bShouldLoadData`.

### Protected implementation hooks
```cpp
void MarkUnapplied();
virtual void StoreAppliedValueFromCurrentValue();
virtual void ApplySettingImplementation(bool bUserRequest);
virtual void SetDefaultValueImplementation();
```
* **Specifiers:** Protected C++ helpers/hooks; the three implementation hooks use `PURE_VIRTUAL`.
* **Behavior:** `MarkUnapplied()` clears `bIsApplied`. Derived implementations copy their value to committed state, enact it on the target, and establish the default respectively.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnSettingPossibleValuesUpdated` | `FSettingUpdated(const ULimenSetting*)` | No base broadcast; derived option providers should broadcast when options change. |
| `OnSettingUpdated` | `FSettingUpdated(const ULimenSetting*)` | Base `SetDefaultValue()` and derived value setters notify of changed current values. |
| `OnSettingApplied` | `FSettingUpdated(const ULimenSetting*)` | At the end of `ApplySetting()`, after apply and applied-state storage. |
| `OnSettingEditableStateChanged` | `FSettingUpdated(const ULimenSetting*)` | No base broadcast; derived editability changes must broadcast it. |

## Lifecycle & Usage Notes

Settings are subsystem-managed storage items and retain their owner weakly. Initialization applies defaults before storage loading; `SetDefaultValue()` stages a value, while `ApplySetting()` commits/applies it. Bind delegates through their accessors and remove bindings when the listener lifetime ends.

```cpp
ULimenSetting* Setting = SettingsSubsystem->GetSetting(MySettingClass);
if (Setting && Setting->CanEdit())
{
    Setting->SetDefaultValue();
    Setting->ApplySetting(true);
}
```

## Related
* [Setting Types System](limen-modular-settings-system-setting-types.md)
* [Settings Subsystem System](limen-modular-settings-system-settings-subsystem.md)
* [Module Overview](limen-modular-settings-overview.md)