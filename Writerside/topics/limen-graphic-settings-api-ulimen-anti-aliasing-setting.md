# ULimenAntiAliasingSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenAntiAliasingSetting.h"` |
 **Inherits** | `ULimenSelectionSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This selection setting exposes anti-aliasing modes and applies each mode's configured console variables. The built-in definitions include Disabled, FXAA, MSAA, TAA, and TSR; MSAA is included only when the forward-shading CVar is present and nonzero. The default selection is TSR.

Each protected definition is an `FAntiAliasingSetting` containing a selection entry and its integer CVar map. During `SetDefaults`, the class creates application handles from those maps and populates `PossibleSelections`.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `NONE` | `FAntiAliasingSetting` | Disabled entry; `r.AntiAliasingMethod=0` | `EditAnywhere, Category="Anti Aliasing Setting"` | Disabled mode's entry and CVar assignments. |
| `FXAA` | `FAntiAliasingSetting` | FXAA entry; `r.AntiAliasingMethod=1`, `r.FXAA.Quality=5` | `EditAnywhere, Category="Anti Aliasing Setting"` | Fast Approximate Anti-Aliasing configuration. |
| `MSAA` | `FAntiAliasingSetting` | MSAA entry; method 3 and sample count 8 | `EditAnywhere, Category="Anti Aliasing Setting"` | Multi-Sample Anti-Aliasing configuration, added only when `IsMSAASupported()` is true. |
| `TAA` | `FAntiAliasingSetting` | TAA entry; method 2 and temporal quality 2 | `EditAnywhere, Category="Anti Aliasing Setting"` | Temporal Anti-Aliasing configuration. |
| `TSR` | `FAntiAliasingSetting` | TSR entry; method 4 and TSR-related values initialized in the constructor | `EditAnywhere, Category="Anti Aliasing Setting"` | Temporal Super Resolution configuration and default selection. |
| `SettingsCVars` | `TArray<Limen::ModularSettings::FConsoleSettingPtr>` | Empty until `SetDefaults` | C++ private member | CVar handles corresponding to included selection entries. |

## Functions

### `ULimenAntiAliasingSetting`
```cpp
ULimenAntiAliasingSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets development name `setting_antialiasing`, category `Graphics`, display text and description, and initializes the five option definitions. TSR receives `r.AntiAliasingMethod=4`, temporal quality 2, and the `r.TSR.*` assignments configured in the constructor.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base method, reserves selection capacity, creates CVar handles and choices for Disabled and FXAA, adds MSAA only when supported, then adds TAA and TSR. Sets `DefaultSelectionId` to the TSR entry.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — apply origin; unused.
* **Returns:** None.
* **Behavior:** Finds the handle whose name matches `GetCurrentValue().Id`, checks the lookup, and applies the selected CVar map.

### `IsMSAASupported`
```cpp
virtual bool IsMSAASupported() const;
```
* **Specifiers:** C++ only; protected virtual
* **Parameters:** None.
* **Returns:** `true` if `r.ForwardShading` exists and its integer value is nonzero; otherwise `false`.
* **Behavior:** Looks up the CVar through a function-static pointer and tests it. The lookup is cached after the first call.

## Lifecycle & Usage Notes

`SetDefaults` must run before applying a choice because it creates the CVar handles. A custom selection ID without a matching handle reaches a `checkf` failure in the apply method. `IsMSAASupported` uses `r.ForwardShading` as the sole support gate and caches the CVar pointer for the lifetime of the process.

## Related
* [Rendering Quality](limen-graphic-settings-system-rendering-quality.md)
* [Anti-Aliasing Definition API Reference](limen-graphic-settings-api-f-anti-aliasing-setting.md)