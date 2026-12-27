# Display Language

 | |
 :--- | :--- |
 **Module** | `LimenGameSettings` |
 **Entry Point** | `ULimenCultureSetting`, created by `ULimenGameSettingsSubsystem` |
 **Dependencies** | `LimenModularSettings`, `Core`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

A language menu has to offer only the languages the game is actually localized into, show them in a readable form, and switch the engine when the player picks one. `ULimenCultureSetting` builds that list at runtime from the engine's localization data, so no culture list has to be maintained by hand.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenCultureSetting`](limen-game-settings-api-ulimen-culture-setting.md) | Builds the culture choices and applies the selected culture. |
 [`ULimenSelectionSetting`](limen-modular-settings-api-ulimen-selection-setting.md) | Base class from `LimenModularSettings`. Holds the choices (`PossibleSelections`), the default id, and the current value. |
 `FSelectionSettingEntry` | One choice. `Id` is the culture name and `SettingEntryDisplayText` is the culture's native name. |
 `FTextLocalizationManager` | Engine source of the localized culture names. |
 `FInternationalization` | Engine service that resolves and sets cultures. |

Display metadata set by the constructor:

 Field | Value |
 :--- | :--- |
 `DevelopmentName` | `setting_culture` |
 `Category` | `Language` |
 `DisplayName` | `Display Language` |
 `Description` | `The language to display.` |

## Lifecycle & Data Flow

### 1. Initialization: `SetDefaults()`

1. Calls `Super::SetDefaults()`.
2. Empties `PossibleSelections`, so calling it again does not duplicate choices.
3. Reads the cultures with game localization (`ELocalizationLoadFlags::Game`).
4. Adds one entry for each culture name that resolves to a valid culture.
5. Adds the current culture if the list does not already contain it.
6. Sets `DefaultSelectionId` to the current culture.

The default is therefore the culture that is active **when `SetDefaults()` runs**, not a fixed project value.

<!-- TODO: verify when ULimenModularSettingsSubsystem or InitializeSetting calls SetDefaults, and how a saved value is restored over the default. -->

### 2. Runtime Execution: `ApplySettingImplementation()`

1. Takes the `Id` of the current value as the culture name.
2. Resolves it with `FInternationalization::GetCulture`.
3. `check` asserts that the culture is valid. Where checks are compiled out, an invalid culture makes the function return without changes.
4. Calls `FInternationalization::SetCurrentCulture` with the name.

The override ignores `bUserRequest` and does not call `Super`. It also queries the localized culture list into a local variable that is never used.

The class does not write the choice to the engine's configuration. Persistence depends on the settings subsystem.

### 3. Teardown

There is nothing to release.

## Decoupling & Extension Points

* Cultures are discovered from localization data. Adding a localization to the project adds a choice without code changes.
* Subclass and override `SetDefaults()` to filter or reorder the choices. Call `Super::SetDefaults()` first.
* Subclass and override `ApplySettingImplementation()` to apply the culture differently. Then list the subclass in `SettingsList`.

## Limitations & Edge Cases

* The culture is process-wide. It is not per player or replicated, and in play-in-editor it is not isolated to the game world.
* `SetCurrentCulture` changes language and locale together. There is no separate text, audio, or number-format choice.
* In a project without compiled game localization, the list may contain only the current culture.
* A value whose id does not resolve to a culture triggers the `check`.
* Choices have no description text.

## Related

* [Quick Start: Display Language](limen-game-settings-quickstart-culture.md)
* [Module Overview](limen-game-settings-overview.md)
