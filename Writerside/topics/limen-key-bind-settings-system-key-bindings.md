# Key Bindings

 | |
 :--- | :--- |
 **Module** | `LimenKeyBindSettings` |
 **Entry Point** | `ULimenKeyBindSubsystem` |
 **Dependencies** | `LimenModularSettings`, `LimenCore`, `EnhancedInput`, `InputCore`, `DeveloperSettings` |

## Overview & Problem Solved

Players expect to change keys, reset them, and find their choices again next session. This system turns every player-mappable entry of the [runtime mapping contexts](limen-key-bind-settings-system-mapping-contexts.md) into a `ULimenKeyBind` modular setting. A settings menu can then treat a key like any other option.

Use it for persisted player choices. To change a key only for the current session, `ULimenKeyBindSubsystem::SetActionKeyMappingByAction` is enough.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenKeyBindSubsystem`](limen-key-bind-settings-api-ulimen-key-bind-subsystem.md) | Creates the settings, names the save data `InputSettings`, and broadcasts `OnKeyBindUpdate`. |
 [`ULimenKeyBind`](limen-key-bind-settings-api-ulimen-key-bind.md) | One setting for one live mapping. Keeps current, applied, and default copies. |
 [`ULimenPlayerMappableKeySettings`](limen-key-bind-settings-api-ulimen-player-mappable-key-settings.md) | Per-mapping metadata and editing rules. |
 [`EInputActionHandlingType`](limen-key-bind-settings-api-e-input-action-handling-type.md) | `NotApplicable`, `Hold`, or `Toggle`. |
 [`FSaveableEnhancedActionKeyMapping`](limen-key-bind-settings-api-f-saveable-enhanced-action-key-mapping.md) | Mapping wrapper whose `Serialize` stores the key name. |
 [`ULimenKeyBindDeveloperSettings`](limen-key-bind-settings-api-ulimen-key-bind-developer-settings.md) | Contexts, subsystem switches, and `SettingsList`. |

`ULimenKeyBind` derives from `ULimenSetting` and implements `TLimenSettingInterface<FEnhancedActionKeyMapping>`. Both come from `LimenModularSettings`, which also drives applying, saving, and loading.

### Mappable Key Settings

`ULimenPlayerMappableKeySettings` extends the engine's `UPlayerMappableKeySettings`.

| Property | Default | Use |
| :--- | :--- | :--- |
| `Name` (inherited) | None | Becomes the setting's `DevelopmentName`. |
| `DisplayName` (inherited) | Empty | Becomes the setting's `DisplayName`. |
| `DisplayCategory` (inherited) | Empty | Becomes the setting's `Category`. |
| `Description` | Empty | Becomes the setting's `Description`. |
| `bEditableInGame` | `true` | Controls whether the setting accepts changes. |
| `bCanOverrideActionHandlingType` | `false` | Allows the handling type to be changed and saved. |
| `InputHandlingType` | `NotApplicable` | How your game should treat the action. |

This module stores `InputHandlingType` but does not act on it. It does not change triggers, so your game code has to implement hold or toggle behavior.

### ULimenKeyBind Operations

| Function | Behavior |
| :--- | :--- |
| `InitializeSetting(Owner, Mapping)` | Copies the metadata, keeps a pointer to the live mapping, stores it as the default, then calls the base initialization. |
| `CanEdit()` | Base `CanEdit()` and `bEditableInGame`. |
| `SetDefaults()` | Calls the parent, then logs an error if no default mapping with an Input Action was assigned. |
| `SetNewValue(Value)` | Rejects a non-editable setting or an invalid value with an error log and returns `false`. Otherwise stores the value as current, broadcasts `OnSettingUpdated`, and returns `true`. |
| `IsValueValid(Value)` | Requires a key other than `EKeys::Invalid` and the same, non-null Input Action as the default mapping. |
| `GetCurrentValue()` | The current value, which may not be applied yet. |
| `GetAppliedValue()` | The stored applied value. |
| `GetSettingValues()` | Always an empty array. |
| `SetInputActionHandlingType(Type)` | Changes the handling type, if the mapping allows it. |

## Lifecycle & Data Flow

### Initialization

1. The subsystem builds the runtime contexts, then calls the base `Initialize`.
2. `LoadDefaultSettingsList` replaces the base implementation. It creates, initializes, and adds one object for every `SettingsList` class. Unset entries are skipped silently. Classes that fail to load are skipped with an error log.
3. It then walks every mapping of every runtime context and ignores those where the engine's `IsPlayerMappable()` is false.
4. A player-mappable mapping whose settings are not `ULimenPlayerMappableKeySettings` is skipped with a warning.
5. For each remaining mapping it creates a `ULimenKeyBind`, initializes it, binds `OnSettingApplied`, and adds it with `AddItem`.

<!-- TODO: verify that the base class calls LoadDefaultSettingsList during Initialize, and in which order it sets defaults, loads saved data, and applies values -->

### Editing and Applying

1. `SetNewValue` changes only the current copy.
2. When the base class applies the setting, `ApplySettingImplementation` writes the current copy over the live mapping. It then requests a rebuild using `RebuiltMappingContextOptions` and `RebuiltMappingContextType` (default `RebuildWithFlush`).
3. `StoreAppliedValueFromCurrentValue` copies the live mapping, not the current copy, into the applied snapshot.
4. When `OnSettingApplied` fires, the subsystem broadcasts `OnKeyBindUpdate` with the applied value. It asserts with `check` that the value has an Input Action.
5. The [local player subsystem](limen-key-bind-settings-system-mapping-contexts.md) receives the broadcast and requests another rebuild.

<!-- TODO: verify that the base class applies the value and stores the applied snapshot before it broadcasts OnSettingApplied -->

### Saving and Loading

* `Serialize` calls the parent and then writes or reads the applied key as an `FName`.
* `SavedInputHandlingType` is marked `SaveGame`.
* Loading replaces only the key of the applied copy. The action, triggers, and modifiers are not taken from the key name.
* `PostDataLoaded` copies the applied value to the current value, restores an overridable handling type, then calls the parent.
* In editor builds, `UseStorageInEditor()` returns `bEnableSavesInEditor` and does not consult the base class.

<!-- TODO: verify that the applied copy already holds the full live mapping before saved data is loaded; loading only restores the key -->
<!-- TODO: verify which archive flags the base class uses, which decides how the SaveGame properties are serialized -->

### Resetting

`SetDefaultValueImplementation` copies the stored default mapping to the current value. The default is the mapping as it was when the setting was initialized, taken from the fresh copy of the asset.

### Teardown

The subsystem releases its runtime contexts in `Deinitialize`. This module adds no save step of its own.

## Decoupling & Extension Points

* **Make a key editable:** Assign `ULimenPlayerMappableKeySettings` to the Input Action, or override the settings on one mapping. No module code changes.
* **Show a fixed key:** Set `bEditableInGame` to `false`.
* **Add other input options:** Put `ULimenSetting` subclasses in `SettingsList`, such as a [sensitivity setting](limen-key-bind-settings-system-input-sensitivity.md).
* **React to changes:** Bind to `OnKeyBindUpdate` (`const FEnhancedActionKeyMapping&`), a native C++ multicast delegate.
* **Subclassing `ULimenKeyBind`:** The class is `Blueprintable`, but the subsystem always creates the native `ULimenKeyBind`. There is no setting to substitute a subclass.

## Limitations & Edge Cases

<warning>

Use `ULimenPlayerMappableKeySettings`, not the plain engine class, on every player-mappable mapping. Mappings with other classes get no key-bind setting.

</warning>

<warning>

Do not add `ULimenKeyBind` to `SettingsList`. Such an object is never linked to a live mapping. It rejects every new value, and applying it dereferences null.

</warning>

<!-- BUG: ULimenKeyBind::ApplySettingImplementation and StoreAppliedValueFromCurrentValue dereference ActiveKeyMappingPtr without a null check -->
<!-- TODO: verify whether the base class applies a setting that was added through SettingsList -->

* **Whole mapping is replaced:** Only the key and the action are validated. Applying copies every field of the current value over the live mapping. Start from `GetCurrentValue()` and change only `Key`.
* **Handling type is shared and immediate:** `SetInputActionHandlingType` writes to the settings object itself, without an apply step, broadcast, or rebuild. Every mapping that uses that object sees the change. For settings inherited from the Input Action, the object belongs to the action asset, which the runtime contexts do not copy.
* **Reset keeps the handling type:** The default mapping references the same settings object, so resetting does not restore `InputHandlingType`.
* **No conflict detection:** The same key can be assigned to several actions.
* **No unbinding:** `SetNewValue` rejects `EKeys::Invalid`.
* **Names:** Mappings that inherit settings from one action share one `Name`. Override the settings per mapping when an action has several keys.

<!-- TODO: verify that DevelopmentName is the key the base class uses to save and find settings -->

* **Direct changes:** `SetActionKeyMappingByAction` does not update the matching setting. A later apply of that setting overwrites the direct change.

## Related
* [Quick Start: Key Bindings](limen-key-bind-settings-quickstart-key-bindings.md)
* [Key Rebinding](limen-key-bind-settings-system-key-rebinding.md)
* [Module Overview](limen-key-bind-settings-overview.md)
