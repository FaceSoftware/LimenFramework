# ULimenAudioSettingsSubsystem

 | |
 :--- | :--- |
 **Module** | `LimenAudioSettings` |
 **Header** | `#include "Subsystems/LimenAudioSettingsSubsystem.h"` |
 **Inherits** | `ULimenModularSettingsSubsystem` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenAudioSettingsSubsystem` is the module's entry point for registering the audio settings configured by the developer. It extends the modular settings subsystem, gives its saved data the name `AudioSettings`, and creates the configured `ULimenSetting` objects when the base subsystem asks it to load its default settings list.

Subsystem existence and editor persistence are controlled by `ULimenAudioDeveloperSettings`. This type does not implement save/load serialization itself; persistence remains with the modular settings base system.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `SubsystemSettings` | `TWeakObjectPtr<const ULimenAudioDeveloperSettings>` | Empty weak pointer | `private, C++ only` | Cached reference to the developer-settings class default object. `LoadDefaultSettingsList()` assigns it before iterating the configured setting classes. |

## Functions

### `ULimenAudioSettingsSubsystem`

```cpp
ULimenAudioSettingsSubsystem();
```
* **Specifiers:** `C++ constructor`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets the inherited `SaveDataName` to `AudioSettings`.

### `ShouldCreateSubsystem`

```cpp
virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
```
* **Specifiers:** `C++ only` override.
* **Parameters:** `Outer` — the outer object supplied by Unreal's subsystem creation process; it is forwarded to the base implementation.
* **Returns:** `false` when the base implementation rejects creation, the developer settings default object is unavailable, or its `bUseSubsystem` option is false; otherwise `true`.
* **Behavior:** Checks `Super::ShouldCreateSubsystem(Outer)` first, then reads `bUseSubsystem` from the default `ULimenAudioDeveloperSettings` object. No subsystem-specific work occurs when the base check rejects creation.

### `UseStorageInEditor`

```cpp
virtual bool UseStorageInEditor() const override;
```
* **Specifiers:** `C++ only` override; available only with `WITH_EDITOR`.
* **Parameters:** None.
* **Returns:** Whether the developer settings object exists and has `bEnableSavesInEditor` enabled.
* **Behavior:** Reads `bEnableSavesInEditor` from the developer settings default object. It does not call the base implementation.

### `LoadDefaultSettingsList`

```cpp
virtual void LoadDefaultSettingsList() override;
```
* **Specifiers:** `C++ only` protected override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Gets and caches the developer settings default object, then iterates its `SettingsList`. Null soft class references are skipped. Each configured class is synchronously loaded, instantiated as a `ULimenSetting` with this subsystem as its outer, initialized by `InitializeSetting(this)`, and registered through `AddItem(NewSetting)`. This override does not call `Super::LoadDefaultSettingsList()`.

## Lifecycle & Usage Notes

Unreal controls the subsystem lifecycle; it is only created when both the base subsystem policy and `bUseSubsystem` allow it. The editor storage policy is separately gated by `bEnableSavesInEditor`. During default-list loading, unset class entries are skipped; a non-null configured class is loaded synchronously, so configuration should reference valid setting classes. The base system owns the setting objects registered with `AddItem`.

## Related
* [Audio Settings Subsystem](limen-audio-settings-system-settings-subsystem.md)
* [Quick Start](limen-audio-settings-quickstart-settings-subsystem.md)
* [ULimenAudioDeveloperSettings](limen-audio-settings-api-ulimen-audio-developer-settings.md)
* [Module Overview](limen-audio-settings-overview.md)