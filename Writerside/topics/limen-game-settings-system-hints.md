# Tutorial Messages

 | |
 :--- | :--- |
 **Module** | `LimenGameSettings` |
 **Entry Point** | `ULimenHintsSetting`, created by `ULimenGameSettingsSubsystem` |
 **Dependencies** | `LimenModularSettings`, `LimenHints`, `LimenGameFramework`, `Core`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

Experienced players often want to hide tutorial messages. `ULimenHintsSetting` exposes that choice as a toggle and forwards it to the hints manager of the active game mode, so code that requests hints does not have to check the preference.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenHintsSetting`](limen-game-settings-api-ulimen-hints-setting.md) | Toggle that enables or disables hints. |
 [`ULimenToggleSetting`](limen-modular-settings-api-ulimen-toggle-setting.md) | Base class from `LimenModularSettings` with the enabled and disabled entries. |
 [`ALimenGameModeBase`](limen-game-framework-api-limen-game-mode-base.md) | Game mode that provides gameplay managers through `GetManager`. |
 [`ALimenHintsManager`](limen-hints-api-a-limen-hints-manager.md) | Manager that receives `EnableHints()` or `DisableHints()`. |

Display metadata set by the constructor:

 Field | Value |
 :--- | :--- |
 `DevelopmentName` | `setting_tutorialmsg` |
 `Category` | `General` |
 `DisplayName` | `Tutorial Messages` |
 `Description` | `Whether to display tutorial (hint) messages.` |
 Enabled entry description | `Enables hints.` |
 Disabled entry description | `Disables hints.` |

`HintsManagerClass` is a protected `TSubclassOf<ALimenHintsManager>` declared `UPROPERTY(EditAnywhere, Category="Hints Setting")`.

## Lifecycle & Data Flow

### 1. Initialization

The constructor sets the metadata and assigns `ALimenHintsManager::StaticClass()` to `HintsManagerClass`. The subsystem then creates and initializes the setting from `SettingsList`.

<!-- TODO: verify the toggle's default value (ULimenToggleSetting) and whether InitializeSetting applies it. -->

### 2. Runtime Execution: `ApplySettingImplementation()`

1. `check` asserts that `HintsManagerClass` is set.
2. Gets the world with `GetWorld()`. Returns if there is none.
3. Gets `ALimenGameModeBase` with `World->GetAuthGameMode`. Returns if there is none.
4. Gets the manager with `GameMode->GetManager<ALimenHintsManager>(HintsManagerClass)`. Returns if there is none.
5. If the current value unformats to `true`, calls `EnableHints()`. Otherwise calls `DisableHints()`.

All early returns are silent. The override ignores `bUserRequest` and does not call `Super`.

### 3. Teardown

The setting holds no reference to the game mode or manager and has nothing to release.

## Decoupling & Extension Points

* Subclass the setting and assign another `HintsManagerClass` to target a derived manager.
* Override `ApplySettingImplementation()` to deliver the preference differently, for example on clients.
* List the subclass in `SettingsList` in place of the original.

## Limitations & Edge Cases

* **No effect on network clients.** The game mode exists only on the authority, so a client's choice is never applied by this class. On a listen server, the host's choice goes to the manager of the shared game mode.
<!-- TODO: verify whether hints are intended to be single-player or host only, or whether another system applies this preference on clients. -->
* A setting with no world, such as one created with `NewObject` outside a game, does nothing when applied.
* The game mode must derive from `ALimenGameModeBase`.
* If the setting is applied before the game mode can return the manager, nothing happens and the class does not retry.
* A new world has a new game mode and manager. This class does not watch for that, so the setting must be applied again.
<!-- TODO: verify whether LimenModularSettings reapplies settings after map travel, and whether ALimenHintsManager reads this preference itself. -->

## Related

* [Quick Start: Tutorial Messages](limen-game-settings-quickstart-hints.md)
* [Module Overview](limen-game-settings-overview.md)
