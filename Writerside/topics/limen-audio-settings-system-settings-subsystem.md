# Audio Settings Subsystem

 | |
 :--- | :--- |
 **Module** | `LimenAudioSettings` |
 **Entry Point** | `ULimenAudioSettingsSubsystem` |
 **Dependencies** | `LimenModularSettings` (public); `CoreUObject`, `Engine`, `DeveloperSettings`, `LimenCore` (private) |

## Overview & Problem Solved

Games usually need one place that owns every audio option, creates them, and saves the player's choices. This system does that for audio. You list setting classes in Project Settings, and `ULimenAudioSettingsSubsystem` creates one object of each. You add or remove an option without changing the module.

It is a thin specialization of `ULimenModularSettingsSubsystem`. The module adds four things:

* The save-data name `AudioSettings`.
* A config switch that controls whether the subsystem is created.
* A config switch that controls saving in the editor.
* The list of setting classes to create.

Use it when audio options should be data-driven and persisted with the other Limen modular settings. If you only need to apply one value and keep nothing, you can create a setting object yourself, as the [Volume Levels](limen-audio-settings-system-volume-levels.md) Quick Start shows.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenAudioSettingsSubsystem`](limen-audio-settings-api-ulimen-audio-settings-subsystem.md) | Decides whether it should exist, names the save data, and instantiates the configured settings. |
 [`ULimenAudioDeveloperSettings`](limen-audio-settings-api-ulimen-audio-developer-settings.md) | `UCLASS(Config="Limen")` object shown in Project Settings as **Limen - Audio Settings**. It declares no properties of its own. |
 `ULimenModularSettingsSubsystem` | External base class. It holds the settings added with `AddItem`. |
 `ULimenModularSettingsSubsystemDeveloperSettings` | External base class of the developer settings. It supplies the members listed below. |
 `ULimenSetting` | External base class of every object in the list. |

The subsystem reads these members of the developer settings:

| Member | How this module uses it |
| :--- | :--- |
| `bUseSubsystem` | The subsystem is created only when this is `true`. |
| `bEnableSavesInEditor` | Returned by `UseStorageInEditor()` in editor builds. |
| `SettingsList` | Soft class references. One setting object is created per non-empty entry, in list order. |

<!-- TODO: verify the declared types, defaults and config specifiers of bUseSubsystem, bEnableSavesInEditor and SettingsList in ULimenModularSettingsSubsystemDeveloperSettings -->
<!-- TODO: verify whether ULimenModularSettingsSubsystem is a UGameInstanceSubsystem or another subsystem type; this decides its lifetime and how to get it -->

## Lifecycle & Data Flow

1. **Construction:** The constructor sets `SaveDataName` to `AudioSettings`.
2. **Creation gate:** `ShouldCreateSubsystem(Outer)` returns `false` if the base class refuses. Otherwise it returns `bUseSubsystem` from the developer settings class default object.
3. **Loading the list:** `LoadDefaultSettingsList()` replaces the base implementation (the `Super` call is commented out). It stores a weak pointer to the developer settings. Then, for each entry in `SettingsList`:
    1. An entry with no path (`IsNull()`) is skipped.
    2. The class is loaded with `LoadSynchronous()`.
    3. If loading returns `nullptr`, the subsystem logs `Failed to load setting class '<path>'!` as an error through `LogTemp` (using `LIMEN_LOG` from `LimenCore`) and moves to the next entry.
    4. A setting object is created with the subsystem as its outer.
    5. `check` asserts that the object exists.
    6. `InitializeSetting(this)` is called on it.
    7. It is added with `AddItem`.
4. **Runtime execution:** Reading, changing, applying, and saving settings go through base-class APIs. This module adds no functions or delegates for them.
5. **Editor storage:** In editor builds, `UseStorageInEditor()` returns `bEnableSavesInEditor` and does not consult the base class.
6. **Teardown:** The module adds no cleanup. It does not restore bus volumes, Sound Class volumes, or FMOD parameters.

<!-- TODO: verify when the base class calls LoadDefaultSettingsList, and when it loads, applies and saves the settings -->

## Decoupling & Extension Points

* **Add an option:** Put any `ULimenSetting` subclass in `SettingsList`, including your own C++ or Blueprint classes. The subsystem does not need to know the concrete type.
* **Disable the feature:** Set `bUseSubsystem` to `false`.
* **Subclassing:** `ShouldCreateSubsystem`, `UseStorageInEditor`, and `LoadDefaultSettingsList` are virtual. A subclass that calls the parent `LoadDefaultSettingsList()` keeps the configured list and can then add more items.

<!-- TODO: verify whether the engine or base class would create both this subsystem and a subclass of it, which would load the same list twice -->

## Limitations & Edge Cases

<warning>

A deleted, renamed, or uncooked class in `SettingsList` does not stop startup. The entry is skipped and only the log reports it. Code and UI that expect that option must handle its absence.

</warning>

* An entry with no path is skipped without any log.
* Each entry is loaded synchronously while the list is built. Large Blueprint settings and the assets they reference are loaded on that call.
* This module does not remove duplicate entries. Two entries of the same class create two objects.
* This module contains no replication code.
* `bEnableSavesInEditor` affects editor builds only.

## Related
* [Quick Start: Audio Settings Subsystem](limen-audio-settings-quickstart-settings-subsystem.md)
* [`ULimenAudioSettingsSubsystem` API Reference](limen-audio-settings-api-ulimen-audio-settings-subsystem.md)
* [`ULimenAudioDeveloperSettings` API Reference](limen-audio-settings-api-ulimen-audio-developer-settings.md)
* [Volume Levels](limen-audio-settings-system-volume-levels.md)
* [Dynamic Range Compression](limen-audio-settings-system-dynamic-range-compression.md)
* [Module Overview](limen-audio-settings-overview.md)
