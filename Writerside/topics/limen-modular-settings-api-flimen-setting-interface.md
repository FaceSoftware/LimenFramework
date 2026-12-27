# FLimenSettingInterface

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "Interfaces/SettingInterfaces.h"` |
 **Inherits** | None |
 **Reflection** | Plain C++ abstract interface (`Limen::ModularSettings`) |

## Purpose & Role

`FLimenSettingInterface` defines the common non-reflected contract implemented by all modular settings. It provides four setting-change delegate types/accessors, editability and reapplication policies, application, and default initialization/reset operations. `ULimenSetting` implements this interface and exposes Blueprint-callable operations through its UObject class.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `ConsoleVariableUserSettingFlag` | `EConsoleVariableFlags` | `ECVF_SetByGameOverride` | `static constexpr` | CVar priority used by the console-setting template when applying values. |

## Functions

### `FSettingUpdated`
```cpp
DECLARE_MULTICAST_DELEGATE_OneParam(FSettingUpdated, const ULimenSetting*);
```
* **Specifiers:** Nested native multicast delegate type
* **Parameters:** Updated `ULimenSetting` pointer.
* **Behavior:** The interface defines the notification signature used by settings to report changes.

### Destructor
```cpp
virtual ~FLimenSettingInterface() = default;
```
* **Specifiers:** Virtual C++ destructor
* **Behavior:** Enables safe destruction through the interface type.

### Delegate accessors
```cpp
virtual FSettingUpdated& GetOnSettingPossibleValuesUpdated() & = 0;
virtual FSettingUpdated& GetOnSettingUpdated() & = 0;
virtual FSettingUpdated& GetOnSettingApplied() & = 0;
virtual FSettingUpdated& GetOnSettingEditableStateChanged() & = 0;
```
* **Specifiers:** Pure virtual, lvalue-qualified
* **Returns:** Mutable references to notifications for possible-values, current-value, applied-value, and editability changes, respectively.

### `CanEdit`
```cpp
virtual bool CanEdit() const = 0;
```
* **Specifiers:** Pure virtual
* **Returns:** Whether this setting may be edited in the current context.

### Reapplication policies
```cpp
virtual bool ShouldReApplyOnPlayerControllerChange() const = 0;
virtual bool ShouldReApplyOnPawnChange() const = 0;
```
* **Specifiers:** Pure virtual
* **Returns:** Whether the subsystem should reapply the value after the local controller or pawn changes, respectively.

### `ApplySetting`
```cpp
virtual void ApplySetting(bool bUserRequest = false) = 0;
```
* **Specifiers:** Pure virtual
* **Parameters:** `bUserRequest` distinguishes user-initiated application from internal application.
* **Behavior:** Applies the current value; implementation defines side effects and state updates.

### `IsApplied`, `SetDefaults`, `SetDefaultValue`
```cpp
virtual bool IsApplied() const = 0;
virtual void SetDefaults() = 0;
virtual void SetDefaultValue() = 0;
```
* **Specifiers:** Pure virtual
* **Behavior:** Report whether current state matches applied state, initialize setting-specific defaults, and stage the default current value respectively.

## Lifecycle & Usage Notes

This is a non-UObject C++ contract, not a reflected Unreal interface. Its pure virtual methods must be implemented by the concrete setting hierarchy. `ULimenSetting` provides the module's implementation and delegates value-specific operations to subclasses.

## Related
* [ULimenSetting API](limen-modular-settings-api-ulimen-setting.md)
* [Setting Types System](limen-modular-settings-system-setting-types.md)
* [Module Overview](limen-modular-settings-overview.md)