# FLimenListenedSetting

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "Components/LimenModularSettingListener.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FLimenListenedSetting` describes one setting/subsystem class pair used by `ULimenModularSettingListener`. The listener binds to each configured subsystem class and, when it receives an update, forwards it only when the setting instance matches the configured setting class and belongs to the configured subsystem class. Setting-class matching includes derived classes through `IsA()`.

This struct is a configuration record, not a setting instance or a delegate. It is editable as part of the listener's `SettingsToListen` array; it does not declare constructors or methods beyond the generated struct body.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `SettingClass` | `TSoftClassPtr<ULimenSetting>` | Empty | `EditAnywhere`, Category `Settings` | Setting class to accept, including instances of subclasses. The listener calls `.Get()` while filtering, so the class must be resolved for a match. |
| `SubsystemClass` | `TSubclassOf<ULimenModularSettingsSubsystem>` | Unset | `EditAnywhere`, Category `Settings` | Subsystem class used both to obtain a subsystem from the local player and to verify the setting's owning subsystem. |

## Functions

No functions are declared.

## Lifecycle & Usage Notes

Add records to `ULimenModularSettingListener::SettingsToListen` when only selected setting/subsystem pairs should be forwarded. Both class fields must be configured; the listener skips subsystem binding when `SubsystemClass` is unset and does not match callbacks when either field is unresolved. An empty `SettingsToListen` array instead binds the default modular-settings subsystem and forwards every non-null setting update.

## Related
* [ULimenModularSettingListener API](limen-modular-settings-api-ulimen-modular-setting-listener.md)
* [Settings Subsystem System](limen-modular-settings-system-settings-subsystem.md)