# ULimenModularSettingsSubsystemDeveloperSettings

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "Developer/LimenModularSettingsSubsystemDeveloperSettings.h"` |
 **Inherits** | `UDeveloperSettings` |
 **Reflection** | `UCLASS(Config="Limen", Abstract)` |

## Purpose & Role

`ULimenModularSettingsSubsystemDeveloperSettings` is an abstract project-settings base for configuring which setting classes a concrete modular settings subsystem should load. Subclass it for a particular settings subsystem, then use its soft class list and storage switches from that subsystem's implementation. Its constructor places the settings section under Project Settings → Game → Modular Settings.

All behavior is implemented inline in the public header; there is no corresponding `.cpp` in this module.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `bUseSubsystem` | `bool` | `false` | `EditAnywhere, Config`, Category `Settings` | Configuration flag indicating whether to use the subsystem settings configuration. |
| `SettingsList` | `TArray<TSoftClassPtr<ULimenSetting>>` | Empty | `EditAnywhere, Config`, Category `Settings` | Soft references to setting classes for a subsystem to instantiate/manage. |
| `bEnableSavesInEditor` | `bool` | `false` | `EditAnywhere, Config`, Category `Settings`, `WITH_EDITORONLY_DATA` | Editor-only configuration for enabling persistent saves while running in editor. |

## Functions

### `ULimenModularSettingsSubsystemDeveloperSettings`
```cpp
ULimenModularSettingsSubsystemDeveloperSettings();
```
* **Specifiers:** Inline constructor
* **Behavior:** Sets `CategoryName` to `Game` and `SectionName` to `Modular Settings`.

### `GetContainerName`
```cpp
virtual FName GetContainerName() const override;
```
* **Specifiers:** C++ `UDeveloperSettings` override
* **Returns:** `Project`, which places the section in Project Settings.

### `GetSectionText`
```cpp
virtual FText GetSectionText() const override;
```
* **Specifiers:** C++ override compiled with `WITH_EDITOR`
* **Returns:** Localized text generated from `SectionName`.

## Lifecycle & Usage Notes

The class is abstract, so create a concrete subclass and configure that class's config values. `bEnableSavesInEditor` is absent from non-editor-only data builds; its existence does not itself call the subsystem's `UseStorageInEditor()` policy.

## Related
* [Settings Subsystem System](limen-modular-settings-system-settings-subsystem.md)
* [Quick Start: Settings Subsystem](limen-modular-settings-quickstart-settings-subsystem.md)
* [ULimenModularSettingsSubsystem API](limen-modular-settings-api-ulimen-modular-settings-subsystem.md)