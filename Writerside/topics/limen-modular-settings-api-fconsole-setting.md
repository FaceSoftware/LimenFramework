# FConsoleSetting

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "Interfaces/SettingInterfaces.h"` |
 **Inherits** | None |
 **Reflection** | Plain C++ abstract struct (`Limen::ModularSettings`) |

## Purpose & Role

`FConsoleSetting` is the polymorphic contract for a named collection of console-variable overrides. It lets callers hold different typed console settings through `FConsoleSettingPtr` and invoke apply/reset without knowing their value type. `TConsoleSetting<SettingValue>` supplies the map-backed implementation.

## Properties

No data members are declared by this interface struct.

## Functions

### Constructors and destructor
```cpp
FConsoleSetting() = default;
FConsoleSetting(const FConsoleSetting& Other) = default;
FConsoleSetting(FConsoleSetting&& Other) = default;
virtual ~FConsoleSetting() = default;
```
* **Specifiers:** C++ special members
* **Behavior:** Default construction, copying, moving, and polymorphic destruction are supported.

### `GetName`, `SetName`
```cpp
virtual FString GetName() const = 0;
virtual void SetName(const FString& InName) = 0;
```
* **Specifiers:** Pure virtual
* **Parameters:** `InName` — Name assigned to the logical setting.
* **Returns:** `GetName()` returns the setting's name; the setter replaces it.

### `ApplyCVars`, `ResetCVars`
```cpp
virtual void ApplyCVars() = 0;
virtual void ResetCVars() = 0;
```
* **Specifiers:** Pure virtual
* **Behavior:** Implementations apply stored CVar overrides or clear their stored override map.

## Lifecycle & Usage Notes

This abstract value type does not itself own a settings subsystem or apply any concrete values. Use `MakeConsoleSetting<ValueType>()` or construct a `TConsoleSetting<ValueType>` implementation, then use an owning shared pointer.

## Related
* [TConsoleSetting API](limen-modular-settings-api-tconsole-setting.md)
* [Setting Types System](limen-modular-settings-system-setting-types.md)
* [Module Overview](limen-modular-settings-overview.md)