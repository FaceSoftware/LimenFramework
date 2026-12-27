# TConsoleSetting

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "Interfaces/SettingInterfaces.h"` |
 **Inherits** | `FConsoleSetting` |
 **Reflection** | Plain C++ struct template (`Limen::ModularSettings`) |

## Purpose & Role

`TConsoleSetting<SettingValue>` stores a named map of console-variable names and values of one type. It supports add-or-replace operations, applying every stored value to a registered CVar, and clearing the map. The CVar must already exist when applying: implementation uses `check` on the lookup result.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Name` | `FString` | Empty | Protected C++ member | Logical setting name returned by `GetName()`. |
| `CVars` | `TMap<FString, SettingValue>` | Empty | Protected C++ member | CVar names and pending values to apply. |

## Functions

### Constructors
```cpp
TConsoleSetting() = default;
explicit TConsoleSetting(const FString& InName);
```
* **Specifiers:** C++ constructors
* **Parameters:** `InName` — Optional initial logical name.
* **Behavior:** Default constructor leaves the name/map empty; named constructor assigns `Name`.

### `GetName`, `SetName`
```cpp
virtual FString GetName() const override;
virtual void SetName(const FString& InName) override;
```
* **Specifiers:** C++ overrides
* **Behavior:** Return or replace `Name`.

### `AddCVar`
```cpp
virtual void AddCVar(const FString& InCVarName, const SettingValue InCVarValue);
virtual void AddCVar(TPair<const FString, const SettingValue> InCVar);
```
* **Specifiers:** C++ overloads
* **Parameters:** A CVar name/value or a pair containing those values.
* **Behavior:** Uses `TMap::Add`, replacing any existing map value under the same name.

### `AddCVars`
```cpp
virtual void AddCVars(const TMap<FString, SettingValue>& InCVars);
```
* **Specifiers:** C++ method
* **Parameters:** Map of names to values.
* **Behavior:** Appends the map entries to `CVars`; duplicate keys are replaced according to `TMap::Append` semantics.

### `ApplyCVars`
```cpp
virtual void ApplyCVars() override;
```
* **Specifiers:** C++ override
* **Behavior:** Returns immediately for an empty map. Otherwise finds each named CVar, asserts it exists with `check`, then sets its value using `FLimenSettingInterface::ConsoleVariableUserSettingFlag` (`ECVF_SetByGameOverride`).

### `ResetCVars`
```cpp
virtual void ResetCVars() override;
```
* **Specifiers:** C++ override
* **Behavior:** Empties the stored map; it does not restore prior CVar values.

## Lifecycle & Usage Notes

The template's `SettingValue` must be supported by `IConsoleVariable::Set`. Applying a setting with a misspelled or unregistered CVar triggers a check failure. `ResetCVars()` only clears this descriptor's staged entries and does not reset engine variables.

## Related
* [FConsoleSetting API](limen-modular-settings-api-fconsole-setting.md)
* [Setting Types System](limen-modular-settings-system-setting-types.md)
* [Module Overview](limen-modular-settings-overview.md)