# ULimenModularSettingsSubsystem

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "Subsystems/LimenModularSettingsSubsystem.h"` |
 **Inherits** | `ULimenLocalPlayerStorageSubsystem` |
 **Reflection** | `UCLASS(Abstract, BlueprintType)` |

## Purpose & Role

`ULimenModularSettingsSubsystem` manages setting instances for a local player. It is the lookup and reset point for setting classes, initializes their storage-backed lifecycle, relays applied-setting updates, and tracks the player controller and pawn so opted-in settings can be reapplied after possession changes. A concrete subclass must provide its default-setting population and editor storage policy.

The subsystem declines creation on dedicated servers. Storage setup is delegated to its parent, and managed settings are registered for application notifications before they are told that subsystem initialization is complete.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnPlayerControllerChanged` | `FPlayerControllerChangedDelegate` | Empty | Public C++ multicast delegate | Broadcast with the newly tracked controller when a non-null controller is processed. |
| `OnPawnChanged` | `FPawnChangedDelegate` | Empty | Public C++ multicast delegate | Broadcast with the newly tracked non-null pawn. |
| `OnSettingUpdated` | `FSettingUpdated` | Empty | Public C++ multicast delegate | Broadcast after an applied setting causes a save. |
| `CurrentPlayerController` | `TWeakObjectPtr<APlayerController>` | Unset | Private C++ member | Currently tracked controller. |
| `CurrentPawn` | `TWeakObjectPtr<APawn>` | Unset | Private C++ member | Pawn currently possessed by the tracked controller. |

## Functions

### `Initialize`
```cpp
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
```
* **Specifiers:** C++ subsystem lifecycle override
* **Behavior:** Calls the subclass hook `LoadDefaultSettingsList()`, initializes parent storage when editor storage is enabled (or outside editor), enumerates settings and binds each `OnSettingApplied` to `SettingApplied`, then calls `NotifySubsystemInitialized(this)` on each setting.

### `Deinitialize`
```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** C++ subsystem lifecycle override
* **Behavior:** Removes world-initialization delegates for this object, calls `Save()`, and conditionally deinitializes parent storage according to the same editor policy.

### `ShouldCreateSubsystem`
```cpp
virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
```
* **Specifiers:** C++ subsystem lifecycle override
* **Returns:** `false` if the parent rejects creation or the process is a dedicated server; otherwise `true`.

### `PlayerControllerChanged`
```cpp
virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;
```
* **Specifiers:** C++ lifecycle override
* **Parameters:** `NewPlayerController` — Controller the local-player subsystem has selected.
* **Behavior:** Calls the parent, stores the controller weakly, and returns if it is invalid. For each setting with controller-reapply enabled, calls `ReapplySetting()` so the applied value is pushed again without committing pending edits or broadcasting `OnSettingApplied`. Then broadcasts the controller delegate, binds `PawnChanged` to possession changes, and immediately processes the controller's current pawn.

### `CanEditSetting`
```cpp
bool CanEditSetting(const TSubclassOf<ULimenSetting>& Class) const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen|Modular Settings")`
* **Returns:** `true` only if a managed instance exists for `Class` and its `CanEdit()` returns true.

### `ResetAllToDefault`
```cpp
void ResetAllToDefault();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen|Modular Settings")`
* **Behavior:** For every managed setting, stages its configured default and immediately applies it.

### `ResetSettingToDefault`
```cpp
void ResetSettingToDefault(const TSubclassOf<ULimenSetting>& Class);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen|Modular Settings")`
* **Parameters:** `Class` — Managed setting class to find.
* **Behavior:** If an instance exists, stages and applies its default; silently returns if not found.

### `GetSetting`
```cpp
ULimenSetting* GetSetting(TSubclassOf<ULimenSetting> Class) const;
template<typename T = ULimenSetting> T* GetSetting();
```
* **Specifiers:** First overload is `UFUNCTION(BlueprintCallable, Category = "Limen|Modular Settings", meta = (DeterminesOutputType = Class))`; typed overload is C++ template.
* **Returns:** Managed setting for the requested class, or `nullptr` if absent; typed overload casts the class's setting to `T`.

### `GetCurrentPlayerController`, `GetCurrentPlayerControllerPawn`
```cpp
template<typename T = APlayerController> T* GetCurrentPlayerController() const;
template<typename T = APawn> T* GetCurrentPlayerControllerPawn() const;
```
* **Specifiers:** C++ templates; the requested type must derive from the corresponding engine base class.
* **Returns:** Cast of the weak tracked pointer, or `nullptr` if invalid/incompatible.

### `UseStorageInEditor`
```cpp
virtual bool UseStorageInEditor() const;
```
* **Specifiers:** Public pure virtual contract via `PURE_VIRTUAL`
* **Returns:** Whether storage should be initialized and deinitialized in editor builds. The macro fallback returns false.

### `PawnChanged`
```cpp
virtual void PawnChanged(APawn* OldPawn, APawn* NewPawn);
```
* **Specifiers:** Protected `UFUNCTION()` callback
* **Parameters:** `OldPawn` is not read; `NewPawn` becomes the tracked pawn.
* **Behavior:** Stores the new pawn and returns if invalid. It applies settings opted into pawn-change reapplication, then broadcasts `OnPawnChanged`.

### `LoadDefaultSettingsList`, `SettingApplied`
```cpp
virtual void LoadDefaultSettingsList();
virtual void SettingApplied(const ULimenSetting* UpdatedSetting);
```
* **Specifiers:** Protected C++ hooks; `LoadDefaultSettingsList` is `PURE_VIRTUAL`.
* **Behavior:** The concrete subsystem populates available settings in `LoadDefaultSettingsList()` before storage loads. `SettingApplied()` saves the subsystem state and broadcasts `OnSettingUpdated` with the setting.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnPlayerControllerChanged` | `(APlayerController*)` | After a non-null controller has been stored and opted-in controller settings reapplied. |
| `OnPawnChanged` | `(APawn*)` | After a non-null pawn has been stored and opted-in pawn settings reapplied. |
| `OnSettingUpdated` | `FSettingUpdated(const ULimenSetting*)` | `SettingApplied()` saves and then forwards the applied setting. |

## Lifecycle & Usage Notes

Implement both pure-virtual contracts in a concrete subsystem; register/populate settings from `LoadDefaultSettingsList()` before parent storage initialization. The subsystem is tied to a local player and is absent on dedicated servers. Reapply callbacks run only for non-null controller/pawn changes. Reset helpers immediately apply and therefore save through the setting-applied binding.

## Related
* [Settings Subsystem System](limen-modular-settings-system-settings-subsystem.md)
* [Quick Start: Settings Subsystem](limen-modular-settings-quickstart-settings-subsystem.md)
* [ULimenSetting API](limen-modular-settings-api-ulimen-setting.md)