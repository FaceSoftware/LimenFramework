# Setting Types

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Entry Point** | `ULimenSetting` |
 **Dependencies** | `Core`, `LimenCore`, `LimenStorage` (public); `CoreUObject`, `Engine` (private) |

## Overview & Problem Solved

A setting is one thing the player can change: a frame rate limit, a quality preset, or an on/off switch. This system gives every such option the same shape:

* A **current** value, which can be edited freely.
* An **applied** value, which is the last committed value and the one that is persisted.
* A **default** value used on first run and on reset.
* Four notifications that UI and game code can subscribe to.

Each setting is a `UObject` that derives from `ULimenStorageItem`, so it carries a `DevelopmentName`, a `DisplayName`, and a `Category`, and can be saved by the storage layer. You write one subclass per option and implement what "apply" means for it. The [Settings Subsystem](limen-modular-settings-system-settings-subsystem.md) hosts the instances, and the [Settings Widgets](limen-modular-settings-system-settings-widgets.md) display them.

Choose the base class by the kind of value:

| You need | Derive from |
| :--- | :--- |
| A number between a minimum and a maximum | `ULimenValueSetting` |
| One option out of a list | `ULimenSelectionSetting` |
| On or off | `ULimenToggleSetting` |
| Another value type | `ULimenSetting`. You then also implement storing, resetting, reapplying, and persistence of the value. |

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenSetting`](limen-modular-settings-api-ulimen-setting.md) | Abstract root. Initialization, apply, reapply, and reset flow, save-load gating, and the four delegates. `NotBlueprintable`. |
 [`ULimenValueSetting`](limen-modular-settings-api-ulimen-value-setting.md) | Abstract `float` setting limited to a minimum and maximum. |
 [`ULimenSelectionSetting`](limen-modular-settings-api-ulimen-selection-setting.md) | Abstract setting that holds one entry out of a list. |
 [`ULimenToggleSetting`](limen-modular-settings-api-ulimen-toggle-setting.md) | Selection setting with an Enabled and a Disabled entry. Can be used as it is. |
 [`FSelectionSettingEntry`](limen-modular-settings-api-f-selection-setting-entry.md) | One selectable option: `Id`, display text, description text. |
 [`FLimenSettingInterface`](limen-modular-settings-api-flimen-setting-interface.md) | Type-independent contract (delegates, apply, reset, editability) in `Limen::ModularSettings`. |
 [`TLimenSettingInterface`](limen-modular-settings-api-tlimen-setting-interface.md) | Typed contract (`SetNewValue`, `IsValueValid`, `GetSettingValues`, `GetCurrentValue`, `GetAppliedValue`). Used with `float` and `FSelectionSettingEntry`. |
 [`TConsoleSetting`](limen-modular-settings-api-tconsole-setting.md), [`FConsoleSetting`](limen-modular-settings-api-fconsole-setting.md) | Optional helper that stores a named group of console variable values and applies them together. |

```text
ULimenStorageItem                     FLimenSettingInterface
        \                              /
         +------- ULimenSetting ------+
                   |           |
   ULimenValueSetting         ULimenSelectionSetting
   + TLimenSettingInterface   + TLimenSettingInterface
     for float                  for FSelectionSettingEntry
                                       |
                               ULimenToggleSetting
```

### What a subclass must implement

`ApplySettingImplementation(const bool bUserRequest)` pushes the value into the engine or your game. Every concrete child of `ULimenValueSetting` or `ULimenSelectionSetting` has to override it. It is declared with `PURE_VIRTUAL`, so a missing override compiles but raises a fatal error the first time the setting is applied, which is during initialization.

`ULimenToggleSetting` already overrides it with an empty function. On its own it is a stored flag that code reads with `IsEnabled()`. Override the function to act on it.

`StoreAppliedValueFromCurrentValue` is implemented and `final` in both typed base classes. `SetDefaultValueImplementation` is implemented in both and can be overridden.

<warning>

A Blueprint cannot override `ApplySettingImplementation`. A Blueprint child that derives directly from `ULimenValueSetting` or `ULimenSelectionSetting` therefore fails on initialization. Make Blueprint children only of classes that already implement the function, such as your C++ settings or `ULimenToggleSetting`, and use them to change data.

</warning>

## Lifecycle & Data Flow

### 1. Initialization

The `ULimenSetting` constructor assigns placeholder metadata, which every subclass should replace:

| Member | Placeholder |
| :--- | :--- |
| `DevelopmentName` | `DefaultSettingDevelopmentName` |
| `Category` | `DefaultCategory` |
| `DisplayName` | `DefaultSettingDisplayName` |
| `Description` | `Override this in a child class of ULimenSetting` |

The typed classes add their own state:

* `ULimenValueSetting`: default and current value `0`, `DecimalsDisplayed` `0`, step `1`. `ValueRange` is empty.
* `ULimenSelectionSetting`: `DefaultSelectionId` is `DefaultSelection`. `PossibleSelections` is empty.
* `ULimenToggleSetting`: adds the Enabled and Disabled entries and sets the default to Enabled.

`InitializeSetting(Subsystem)` runs once per instance. Later calls return immediately. It does the following in order:

1. Asserts that the subsystem is not null and stores a weak pointer to it.
2. Calls `SetDefaults()`.
3. Calls `SetDefaultValue()`, which broadcasts `OnSettingUpdated`.
4. Calls `ApplySetting()` with `bUserRequest` set to `false`, which broadcasts `OnSettingApplied`.
5. Marks the instance as initialized and eligible to load saved data.

The **default** value is therefore applied to the game before any saved value is read.

At the end of its own initialization, the subsystem calls `NotifySubsystemInitialized` on each setting. Override it when one setting depends on another, for example to subscribe to that setting's `OnSettingUpdated`.

### 2. Runtime Execution

#### Loading saved data

The storage layer asks `ShouldLoadData()`. It returns `true` only when the `ULimenStorageItem` implementation agrees and the setting has been initialized and has not yet been loaded. After the data is restored it calls `PostDataLoaded()`, which closes that gate, so each instance loads once.

| | `ULimenValueSetting` | `ULimenSelectionSetting` |
| :--- | :--- | :--- |
| Persisted field | `StringValue` (`SaveGame`), the applied number as text | `AppliedSelection` (`SaveGame`), the entry `Id` |
| Restores | Current and applied value, parsed with `FCString::Atof` | Current selection, from the saved applied `Id` |
| Validates | Against `ValueRange` | Against `PossibleSelections` |
| Invalid saved data | Logs an error and calls `SetDefaultValue()` | Logs an error and calls `SetDefaultValue()` |
| Pushes to the game | `ApplySetting()` if `CanEdit()` | `ApplySetting()` if `CanEdit()` |

Restoring does not check `CanEdit()`, so a saved choice is not lost when the setting is temporarily locked. In that case:

* `GetCurrentValue()` and `GetAppliedValue()` report the saved value, and `IsApplied()` is `false`.
* The game still runs with the default applied during initialization.
* Nothing applies the value later on its own. Call `ApplySetting()` when your setting becomes editable.

#### Editing and applying

`SetNewValue` changes only the current value:

1. It rejects the value, logs an error, and returns `false` if `CanEdit()` is `false` or `IsValueValid()` fails.
2. Otherwise it stores the value, marks the setting as unapplied, broadcasts `OnSettingUpdated`, and returns `true`.

Setting the value that is already current still marks the setting as unapplied. `ULimenSelectionSetting` also has a `SetNewValue(const FName&)` overload that selects by `Id`.

`ApplySetting(bUserRequest)` then commits it:

1. `ApplySettingImplementation(bUserRequest)` runs.
2. The current value is copied into the applied value.
3. `IsApplied()` becomes `true`.
4. `OnSettingApplied` is broadcast.

`ApplySetting` does not check `CanEdit()` or `IsApplied()`.

<note>

Inside `ApplySettingImplementation`, read `GetCurrentValue()`. During `ApplySetting` the applied value is updated only after your function returns, so `GetAppliedValue()` and `ULimenToggleSetting::IsEnabled()` still report the previous value there.

</note>

#### Reapplying

`ReapplySetting()` pushes the applied value to the game again, for example after the player receives a new pawn. It calls `ApplySettingImplementation(false)` and nothing else: no `OnSettingApplied`, no save, and no change to `IsApplied()`.

The typed classes override it as `final`. They swap the applied value into the current value for the duration of the call and restore the pending edit afterwards. A selection setting uses `DefaultSelectionId` if the applied `Id` is not in `PossibleSelections`.

`ReapplySetting` does not check `CanEdit()`. If you derive directly from `ULimenSetting`, the base version pushes whatever your current value is, so override it to keep pending edits out.

#### Reset

`SetDefaultValue()` calls `SetDefaultValueImplementation()`, marks the setting as unapplied, and broadcasts `OnSettingUpdated`. It does not check `CanEdit()` and does not apply. The setting is reported as unapplied even when the default equals the applied value.

For a value setting, the reset also overwrites the persisted `StringValue` at once. A save triggered before the setting is applied stores the default. A selection setting keeps its persisted `Id` until applied.

#### Validation rules

`ULimenValueSetting::IsValueValid` returns `true` only when all of these hold:

* `ValueRange` has exactly two elements: index `0` is the minimum and index `1` the maximum.
* Both bounds and the tested value are finite.
* The value lies between the bounds, inclusive.

`SetDefaults()` computes the step as ten to the power of minus `DecimalsDisplayed`, so `2` decimals give `0.01`. `SetNewValue` does not snap to this step. It is information for UI code, returned by `GetMinValuePerChange()`. A subclass that overrides `SetDefaults()` must call `Super::SetDefaults()` or the step stays `1`.

For value settings, `GetSettingValues()` returns `ValueRange`, that is the two bounds and not a list of allowed values.

`ULimenSelectionSetting::IsValueValid` compares entries by `Id` only.

#### Selection entries

`FSelectionSettingEntry` compares by `Id`. When you build one from text, the `Id` is `setting_entry_` followed by the lower-cased text:

* The `FText` constructor uses the **source string**, so the `Id` does not change with the language. It does change if you reword the source text, and saved selections then no longer match.
* The `FString` constructor uses the string you pass. Do not pass a translated string.
* The `FName` constructor sets the `Id` directly. It is the most stable choice.

`GetCurrentValue()` and `GetAppliedValue()` return a new entry that holds **only the `Id`**. Its display and description texts are empty. Look the `Id` up in `GetSettingValues()` to get the texts.

`ULimenToggleSetting` keeps `EnabledEntry` and `DisabledEntry` next to the matching entries in `PossibleSelections`. The `SetEnabledEntryDescription` and `SetDisabledEntryDescription` helpers update both and broadcast `OnSettingPossibleValuesUpdated`.

#### Delegates

All four use `FSettingUpdated`, a native multicast delegate with a `const ULimenSetting*` parameter. They are not available to Blueprint.

| Delegate | Broadcast by this module |
| :--- | :--- |
| `OnSettingUpdated` | After a successful `SetNewValue`, after `SetDefaultValue`, and when `PostDataLoaded` restores a saved value. |
| `OnSettingApplied` | At the end of `ApplySetting`. Not by `ReapplySetting`. |
| `OnSettingEditableStateChanged` | Never. Your subclass broadcasts it when its `CanEdit()` result changes. |
| `OnSettingPossibleValuesUpdated` | By the toggle description setters. Your subclass broadcasts it when it changes entries or ranges. |

#### Console variable helper

`Limen::ModularSettings::MakeConsoleSetting` creates a shared `TConsoleSetting` holding console variable names and values:

* `AddCVar` and `AddCVars` add or replace entries.
* `ApplyCVars()` sets every stored variable with `ECVF_SetByGameOverride`.
* `ResetCVars()` empties the stored list. It does **not** restore the previous console variable values.

`ApplyCVars()` asserts that each variable exists. A misspelled name, or a variable from a module that is not loaded, stops the game in builds with `check` enabled and is a null pointer access otherwise.

### 3. Teardown

Settings have no teardown hook of their own. They hold only a weak pointer to the owning subsystem, and their lifetime follows the subsystem that registered them. Values already pushed to the game, such as console variables, are not reverted.

## Decoupling & Extension Points

| Override | Use it to |
| :--- | :--- |
| `ApplySettingImplementation` | Push the current value into the engine or your game. |
| `SetDefaults` | Prepare data needed before the first apply, such as presets or ranges. |
| `SetDefaultValueImplementation` | Compute the default at runtime, for example from hardware. Call `Super` or set the value another way. |
| `CanEdit` | Block editing on unsupported hardware or in certain game states. |
| `ShouldReApplyOnPlayerControllerChange` | Ask the subsystem to reapply for a new player controller. |
| `ShouldReApplyOnPawnChange` | Ask the subsystem to reapply for a new pawn. |
| `NotifySubsystemInitialized` | Connect to other settings. |
| `PostDataLoaded` | React to restored data. Call `Super`. |
| `ShouldLoadData` | Block loading of saved data. Call `Super`. |
| `FormatSetting`, `UnFormatSetting` | Convert between `bool` and toggle entries. |

`GetOwnerSubsystem()` returns the owning subsystem, optionally cast to a derived type. It uses `CastChecked`, so call it only after `InitializeSetting`.

## Limitations & Edge Cases

* `ApplySettingImplementation` first runs while the subsystem is initializing. Do not assume that a world, player controller, or pawn exists. Settings that need them should return `true` from the matching `ShouldReApply...` function and tolerate their absence.
* `DefaultSettingValue` and `DefaultSelectionId` are never validated. An invalid default is applied.
* A saved value setting string that is not a number is parsed as `0`, which is accepted if `0` is in range.
* The module contains no replication code. Settings are local to a player.
* The module has no thread synchronization. Use settings from the game thread.
* `ULimenSetting::InvalidSelectionApplyAttemptMessage` is declared but not used.

## Related
* [Quick Start: Setting Types](limen-modular-settings-quickstart-setting-types.md)
* [Settings Subsystem](limen-modular-settings-system-settings-subsystem.md)
* [Settings Widgets](limen-modular-settings-system-settings-widgets.md)
* [Module Overview](limen-modular-settings-overview.md)
