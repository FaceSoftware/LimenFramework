# ULimenGameSettingsSubsystem

 | |
 :--- | :--- |
 **Module** | `LimenGameSettings` |
 **Header** | `#include "Subsystems/LimenGameSettingsSubsystem.h"` |
 **Inherits** | `ULimenModularSettingsSubsystem` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenGameSettingsSubsystem` specializes the modular settings subsystem for game-facing settings. It uses the persistent data name `GameSettings`, can be disabled through the game-settings developer configuration, and creates the setting objects listed in that configuration. It is the runtime boundary between the module's developer-provided class list and the instantiated `ULimenSetting` objects.

The subsystem owns its cached developer-settings object as a reflected UObject reference. When loading the list, it resolves each configured class synchronously, initializes a new setting with this subsystem as its owner, and adds the initialized item to the inherited subsystem collection. It deliberately implements the list-loading path itself rather than calling the base implementation.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `SubsystemSettings` | `TObjectPtr<const ULimenGameSettingsDeveloperSettings>` | Not explicitly assigned in this class | `UPROPERTY()`; private | Cached reference to the developer settings object. `LoadDefaultSettingsList()` assigns it from `GetDefault<ULimenGameSettingsDeveloperSettings>()` and reads its configured class list. |

## Functions

### `ULimenGameSettingsSubsystem`

```cpp
ULimenGameSettingsSubsystem();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets the inherited `SaveDataName` to `"GameSettings"`, distinguishing this subsystem's persistent settings data.

### `ShouldCreateSubsystem`

```cpp
virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
```
* **Specifiers:** C++ only; overrides the inherited subsystem creation check.
* **Parameters:**
  * `Outer` — The UObject that would own the subsystem; it is passed to the superclass check.
* **Returns:** `false` if the superclass rejects creation, the developer settings object is unavailable, or its `bUseSubsystem` option is false; otherwise `true`.
* **Behavior:** Checks `Super::ShouldCreateSubsystem(Outer)` first. Only if that succeeds does it read the default `ULimenGameSettingsDeveloperSettings` object and return the configured enable flag.

### `UseStorageInEditor`

```cpp
virtual bool UseStorageInEditor() const override;
```
* **Specifiers:** C++ only; override compiled only with `WITH_EDITOR`.
* **Parameters:** None.
* **Returns:** `true` only when the developer settings object exists and `bEnableSavesInEditor` is enabled.
* **Behavior:** Reads the editor-persistence option directly. The implementation does not call the superclass implementation, so the returned value is controlled by this setting rather than inherited editor-storage policy.

### `LoadDefaultSettingsList`

```cpp
virtual void LoadDefaultSettingsList() override;
```
* **Specifiers:** C++ only; protected override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Caches the default `ULimenGameSettingsDeveloperSettings`, then iterates its `SettingsList`. Null class references are skipped. Each non-null reference is synchronously loaded; a failed load is skipped with a `LogLimenGameSettings` warning containing the class reference. For each successfully loaded class, the method creates a `ULimenSetting` object with this subsystem as its outer, calls `InitializeSetting(this)`, and adds it with `AddItem`. It does not call `Super::LoadDefaultSettingsList()`.

## Delegates & Events

This class declares no delegates or events.

## Lifecycle & Usage Notes

The subsystem is created only when the inherited subsystem policy and the game-specific `bUseSubsystem` option both allow it. In editor builds, persistence is independently controlled by `bEnableSavesInEditor`. Setting class references are resolved synchronously during list loading, so a missing reference is skipped and a class that fails to load produces a warning; setting instances are initialized before being added to the inherited collection. The code assumes `GetDefault<ULimenGameSettingsDeveloperSettings>()` supplies the settings object when loading the list.

## Related

* [Game Settings Subsystem](limen-game-settings-system-settings-subsystem.md)
* [Quick Start: Game Settings Subsystem](limen-game-settings-quickstart-settings-subsystem.md)
* [Module Overview](limen-game-settings-overview.md)