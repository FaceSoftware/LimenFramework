# ULimenSettingWidget

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "UMG/LimenModularSettingsListWidget.h"` |
 **Inherits** | `ULimenWidget` |
 **Reflection** | `UCLASS(Abstract, Blueprintable)` |

## Purpose & Role

`ULimenSettingWidget` is the abstract UMG base for a UI entry representing one `ULimenSetting`. It can be bound directly by a settings list, or can resolve a setting itself from configured subsystem and setting classes during native construction. Its virtual hooks expose binding, value change, applied state, editability, and available-option updates to subclasses.

Both direct binding and configured self-resolution use `BindSetting()`, which subscribes to all four setting delegates. `NativeConstruct()` resolves the configured local-player subsystem and setting only when the widget is not already bound.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `BoundSettingClass` | `TSubclassOf<ULimenSetting>` | Unset | Protected `EditAnywhere`, Category `Setting Widget` | Optional setting class used for self-binding; required with `BoundSettingSubsystem` if not automatically bound by a settings list. |
| `BoundSettingSubsystem` | `TSubclassOf<ULimenModularSettingsSubsystem>` | Unset | Protected `EditAnywhere`, Category `Setting Widget` | Optional local-player subsystem class used for self-binding. |
| `SettingPtr` | `TWeakObjectPtr<ULimenSetting>` | Unset | Private C++ member | Non-owning reference to the bound setting. |
| Delegate handles | `FDelegateHandle` (four) | Invalid | Private C++ members | Keep handles for value, applied, editable-state, and possible-values subscriptions. |

## Functions

### `ULimenSettingWidget`
```cpp
explicit ULimenSettingWidget(const FObjectInitializer& ObjectInitializer);
```
* **Specifiers:** C++ constructor
* **Behavior:** Sets widget visibility to `Visible` through `SetVisibilityInternal()`.

### `BindSetting`
```cpp
virtual void BindSetting(ULimenSetting* InSetting);
```
* **Specifiers:** C++ virtual method
* **Parameters:** `InSetting` — Setting to observe; may be null to unbind.
* **Behavior:** Removes existing delegate handles from the prior valid setting, stores the new weak pointer, binds four event hooks when valid, and calls `SettingBound()` immediately if the widget is already constructed.

### `GetBoundSetting`
```cpp
template<typename T> T* GetBoundSetting();
```
* **Specifiers:** C++ template; `T` must derive from `ULimenSetting`.
* **Returns:** Checked cast of the bound weak pointer. The cast can fail if unbound or the type does not match.

### `NativeConstruct`
```cpp
virtual void NativeConstruct() override;
```
* **Specifiers:** Protected UMG lifecycle override
* **Behavior:** Calls the parent. If both optional class properties are set and no setting is currently bound, it gets the local player context's subsystem and looks up the configured setting. When found, it calls `BindSetting()`, which stores the weak reference, subscribes to the four setting delegates, and invokes `SettingBound()` when the widget is constructed. If already bound, it invokes `SettingBound()` for the valid setting.

### Setting event hooks
```cpp
virtual void SettingBound(const ULimenSetting* Setting);
virtual void SettingUpdated(const ULimenSetting* Setting);
virtual void SettingApplied(const ULimenSetting* Setting);
virtual void SettingEditableStateChanged(const ULimenSetting* Setting);
virtual void SettingPossibleValuesUpdated(const ULimenSetting* Setting);
```
* **Specifiers:** Protected C++ virtual hooks; empty in this base.
* **Parameters:** `Setting` — The setting associated with the bind/change event.
* **Behavior:** Override to populate the UI or respond to the corresponding event. `BindSetting()` connects the last four hooks to setting delegates; it calls `SettingBound()` after the binding operation when constructed.

## Lifecycle & Usage Notes

The settings list can call `BindSetting()` directly, or configure both optional self-binding fields for lookup during `NativeConstruct()`. Self-resolution requires a valid local-player context and an existing setting instance. The base binding method removes the prior setting's delegate handles before subscribing to a replacement or null binding.

## Related
* [Settings Widgets System](limen-modular-settings-system-settings-widgets.md)
* [Quick Start: Settings Widgets](limen-modular-settings-quickstart-settings-widgets.md)
* [ULimenSettingsListWidget API](limen-modular-settings-api-ulimen-settings-list-widget.md)