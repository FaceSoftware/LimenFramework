# TConsoleSettingPtr

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "Interfaces/SettingInterfaces.h"` |
 **Inherits** | `TSharedPtr<TConsoleSetting<SettingValue>>` |
 **Reflection** | Plain C++ struct template (`Limen::ModularSettings`) |

## Purpose & Role

`TConsoleSettingPtr<SettingValue>` is a typed shared-pointer wrapper for `TConsoleSetting<SettingValue>`. It inherits normal `TSharedPtr` operations while providing a converting constructor from the corresponding typed shared pointer. The non-templated alias `FConsoleSettingPtr` instead points to the common `FConsoleSetting` base.

## Properties

No additional data members are declared; pointer storage and reference counting are inherited from `TSharedPtr`.

## Functions

### Constructors and destructor
```cpp
TConsoleSettingPtr() = default;
explicit TConsoleSettingPtr(const TSharedPtr<TConsoleSetting<SettingValue>>& Other);
virtual ~TConsoleSettingPtr() = default;
```
* **Specifiers:** C++ special members
* **Parameters:** `Other` — Shared pointer to a `TConsoleSetting<SettingValue>`.
* **Behavior:** Constructs empty or shares the supplied typed pointer; destruction uses inherited shared ownership semantics.

## Lifecycle & Usage Notes

Copies share the same setting object. Use the `FConsoleSettingPtr` base-typed alias when storage should accept different `SettingValue` specializations through `FConsoleSetting`.

## Related
* [TConsoleSetting API](limen-modular-settings-api-tconsole-setting.md)
* [FConsoleSetting API](limen-modular-settings-api-fconsole-setting.md)
* [Module Overview](limen-modular-settings-overview.md)