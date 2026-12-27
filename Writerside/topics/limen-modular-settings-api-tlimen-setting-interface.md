# TLimenSettingInterface

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "Interfaces/SettingInterfaces.h"` |
 **Inherits** | None |
 **Reflection** | Plain C++ abstract class template (`Limen::ModularSettings`) |

## Purpose & Role

`TLimenSettingInterface<SettingType>` is the typed part of a setting's contract. It provides common operations for validating and staging a value, enumerating configured values, and reading current and applied states. Numeric and selection settings inherit specializations of this template in addition to the non-templated `FLimenSettingInterface`.

## Properties

No properties are declared.

## Functions

### Destructor
```cpp
virtual ~TLimenSettingInterface() = default;
```
* **Specifiers:** Virtual C++ destructor
* **Behavior:** Allows safe destruction through the interface type.

### `SetNewValue`
```cpp
virtual bool SetNewValue(const SettingType& NewValue) = 0;
```
* **Specifiers:** Pure virtual
* **Parameters:** `NewValue` — Candidate value for the setting.
* **Returns:** Whether the implementation accepted the value after its editability and validity checks.

### `IsValueValid`
```cpp
virtual bool IsValueValid(const SettingType& Test) = 0;
```
* **Specifiers:** Pure virtual
* **Parameters:** `Test` — Candidate value to validate.
* **Returns:** Whether the candidate is valid for this setting; concrete policies vary by setting type.

### `GetSettingValues`
```cpp
virtual const TArray<SettingType>& GetSettingValues() const & = 0;
```
* **Specifiers:** Pure virtual, lvalue-qualified
* **Returns:** Const reference to values/options exposed by the setting.

### `GetCurrentValue`, `GetAppliedValue`
```cpp
virtual SettingType GetCurrentValue() const = 0;
virtual SettingType GetAppliedValue() const = 0;
```
* **Specifiers:** Pure virtual
* **Returns:** Current pending value and last applied value respectively.

## Lifecycle & Usage Notes

The interface has no UObject reflection or storage behavior. Implementations decide the value representation, validation, and copy semantics; for example, `ULimenValueSetting` returns floats and `ULimenSelectionSetting` returns selection-entry values.

## Related
* [FLimenSettingInterface API](limen-modular-settings-api-flimen-setting-interface.md)
* [ULimenValueSetting API](limen-modular-settings-api-ulimen-value-setting.md)
* [ULimenSelectionSetting API](limen-modular-settings-api-ulimen-selection-setting.md)