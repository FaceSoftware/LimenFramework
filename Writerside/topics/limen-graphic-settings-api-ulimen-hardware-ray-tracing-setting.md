# ULimenHardwareRayTracingSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenHardwareRayTracingSetting.h"` |
 **Inherits** | `ULimenSelectionSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This selection setting selects hardware or software tracing for Lumen. It depends on the platform's ray-tracing support and coordinates its available options with the general ray-tracing and global-illumination settings. When Lumen is not the selected global-illumination method, it replaces the hardware/software choices with a disabled entry; when Lumen is active, it exposes the tracing modes again.

It also applies the selected option's console variable (`r.Lumen.HardwareRayTracing`) and recalculates whether the setting is editable when either related setting changes.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `HardwareEntryId` | `FName` | ID of the constructor's Hardware entry | `EditAnywhere, Category="Hardware Ray Tracing Setting"` | Selection ID used for the hardware tracing option. |
| `SoftwareEntryId` | `FName` | ID of the constructor's Software entry | `EditAnywhere, Category="Hardware Ray Tracing Setting"` | Selection ID used for the software tracing option. |
| `NoneEntry` | `FSelectionSettingEntry` | Disabled entry created in the constructor | C++ private member | Temporary selection used when Lumen is not the active global-illumination method. |
| `SettingsCVars` | `TArray<Limen::ModularSettings::FConsoleSettingPtr>` | Empty until `SetDefaults` | C++ private member | Handles for applying the hardware/software console-variable values. |
| `bCanEditOverride` | `bool` | `true` in constructor; recalculated from related settings | C++ private member | Additional editability gate used by `CanEdit`. |
| `RTSetting` | `TWeakObjectPtr<ULimenRayTracingSetting>` | Unset until `SetDefaults` | C++ private member | General ray-tracing setting observed for changes and editability. |
| `GISetting` | `TWeakObjectPtr<ULimenGlobalIlluminationSetting>` | Unset until `SetDefaults` | C++ private member | Global-illumination setting observed for changes and option availability. |

## Functions

### `ULimenHardwareRayTracingSetting`
```cpp
ULimenHardwareRayTracingSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets metadata to `setting_lumenhrt` / `Ray-Tracing` / `Lumen Ray-Tracing`, initializes editability to true, creates Hardware and Software entries and a Disabled entry, stores the hardware/software IDs, and picks hardware as the default when `GRHIGlobals.RayTracing.Supported`, otherwise software.

### `CanEdit`
```cpp
virtual bool CanEdit() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The base selection editability result combined with `bCanEditOverride`.
* **Behavior:** Prevents edits when dependent settings or platform state mark this option unavailable.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls `ULimenSelectionSetting::SetDefaults`, recalculates the platform-dependent default, creates console settings mapping Hardware to `r.Lumen.HardwareRayTracing=true` and Software to `false`, then finds the related ray-tracing and global-illumination settings and subscribes to their applied events when present.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — apply origin; unused.
* **Returns:** None.
* **Behavior:** Finds the console-setting handle named by `GetCurrentValue().Id`, checks that one exists, then applies its console variables. The Disabled entry has no matching console setting.

### `RayTracingSettingApplied`
```cpp
void RayTracingSettingApplied(const ULimenSetting* Setting);
```
* **Specifiers:** C++ only; private callback
* **Parameters:** `Setting` — ignored after the stored-reference validity check.
* **Returns:** None.
* **Behavior:** Requires `RTSetting` to be valid and temporarily enables editability for its internal selection updates. If a global-illumination setting exists and Lumen is selected, removes the None entry and, when removed, selects the default hardware/software option based on ray tracing being enabled. If Lumen is not selected, adds the None entry and selects it. Without a GI setting, selects a mode based on ray tracing. It then applies the selection and recalculates editability.

### `GlobalIlluminationSettingApplied`
```cpp
void GlobalIlluminationSettingApplied(const ULimenSetting* Setting);
```
* **Specifiers:** C++ only; private callback
* **Parameters:** `Setting` — ignored after the stored-reference validity check.
* **Returns:** None.
* **Behavior:** Requires `GISetting` to be valid and permits internal changes. For Lumen, removes the None option and chooses hardware/software based on whether the general RT setting is absent or enabled. Otherwise adds/selects None. It applies the selection and recalculates editability.

### `ResolveCanEdit`
```cpp
bool ResolveCanEdit();
```
* **Specifiers:** C++ only; private helper
* **Parameters:** None.
* **Returns:** `true` when neither related setting exists, otherwise true when general ray tracing is enabled or the applied GI method is Lumen.
* **Behavior:** Updates `bCanEditOverride`, broadcasts `OnSettingEditableStateChanged(this)`, and returns the new state. If both weak references are invalid, it returns true immediately without broadcasting.

## Lifecycle & Usage Notes

`SetDefaults` establishes both CVar mappings and listeners and assumes `GetOwnerSubsystem<ULimenGraphicalSettingsSubsystem>()` is valid when it retrieves the related settings. Only Hardware and Software IDs have CVar handles; attempting to apply the Disabled entry fails the `checkf` lookup. The setting's selection list is dynamically changed by applied events from the GI and RT settings. A missing related setting is handled differently by each callback, as detailed above.

<!-- BUG: The Disabled entry is selected and ApplySetting() is called when Lumen GI is inactive, but no matching console-setting handle is created for that entry. -->
<!-- BUG: SetDefaults dereferences the owner graphical-settings subsystem without checking that it exists. -->

## Related
* [Lighting and Ray Tracing](limen-graphic-settings-system-lighting-and-ray-tracing.md)
* [Global Illumination API Reference](limen-graphic-settings-api-ulimen-global-illumination-setting.md)
* [Ray Tracing API Reference](limen-graphic-settings-api-ulimen-ray-tracing-setting.md)