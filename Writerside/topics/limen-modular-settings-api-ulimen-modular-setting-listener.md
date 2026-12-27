# ULimenModularSettingListener

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "Components/LimenModularSettingListener.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenModularSettingListener` is a non-ticking actor component that forwards applied-setting notifications from one or more local-player modular-settings subsystems through its own `OnSettingUpdated` delegate. It must be attached to a player-controller actor to find the local player. With no filters it subscribes to the default `ULimenModularSettingsSubsystem`; otherwise it subscribes to the configured subsystem classes and filters each callback by both setting class and owning subsystem class.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnSettingUpdated` | `FSettingUpdated` | Empty | Public C++ multicast delegate | Broadcast with each non-null setting update that passes the configured filters. |
| `SettingsToListen` | `TArray<FLimenListenedSetting>` | Empty | Protected `EditAnywhere`, Category `Settings` | Pairs a setting class with the subsystem class whose updates should be forwarded. When empty, all non-null updates from the default subsystem are forwarded. |
| `ModularSettingsSubsystem` | `TWeakObjectPtr<ULimenModularSettingsSubsystem>` | Unset | Private `UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess))` | Weak reference to the first subsystem bound while active. |
| `BoundSubsystems` | `TArray<TWeakObjectPtr<ULimenModularSettingsSubsystem>>` | Empty | Private C++ member | Weak references to all bound subsystems, used to remove this component's subscriptions during deactivation. |

## Functions

### `ULimenModularSettingListener`
```cpp
ULimenModularSettingListener();
```
* **Specifiers:** C++ constructor
* **Behavior:** Disables component ticking.

### `Activate`
```cpp
virtual void Activate(bool bReset = false) override;
```
* **Specifiers:** C++ `UActorComponent` override
* **Parameters:** `bReset` — Passed to `Super::Activate`; the component proceeds only when it has a controller owner and `IsActive()` is true after the parent call.
* **Behavior:** Gets the controller's local player. If the component is not already tracking a subsystem, it binds once to the default subsystem when `SettingsToListen` is empty, or to each configured `SubsystemClass` otherwise. Null and duplicate subsystem references are skipped. The first successful binding is stored in `ModularSettingsSubsystem`.

### `Deactivate`
```cpp
virtual void Deactivate() override;
```
* **Specifiers:** C++ `UActorComponent` override
* **Behavior:** Removes this component from every still-valid bound subsystem's `OnSettingUpdated` delegate, clears both subsystem references, then calls the parent implementation.

### `SettingUpdated`
```cpp
virtual void SettingUpdated(const ULimenSetting* Setting);
```
* **Specifiers:** Protected C++ virtual hook
* **Parameters:** `Setting` — Setting passed by the subsystem.
* **Behavior:** Ignores null settings. With no configured records it forwards every non-null update. Otherwise it forwards only when a record has a resolved `SettingClass` and configured `SubsystemClass`, the setting `IsA(SettingClass)`, and its owner subsystem `IsA(SubsystemClass)`.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnSettingUpdated` | `FSettingUpdated(const ULimenSetting*)` | When `SettingUpdated()` receives a subsystem update; the subsystem callback is bound during qualifying activation. |

## Lifecycle & Usage Notes

Only a player-controller owner can provide the expected local-player context. A non-empty filter with an unset subsystem class does not bind that record; an unresolved soft setting class cannot match callbacks. The subsystem delegate reports applied-setting updates, not every pending edit. Deactivation removes the component's bindings from each subsystem it tracked.

## Related
* [Settings Subsystem System](limen-modular-settings-system-settings-subsystem.md)
* [Quick Start: Settings Subsystem](limen-modular-settings-quickstart-settings-subsystem.md)
* [ULimenModularSettingsSubsystem API](limen-modular-settings-api-ulimen-modular-settings-subsystem.md)
* [FLimenListenedSetting API](limen-modular-settings-api-flimen-listened-setting.md)