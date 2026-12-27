# ULimenHintsSetting

 | |
 :--- | :--- |
 **Module** | `LimenGameSettings` |
 **Header** | `#include "Settings/LimenHintsSetting.h"` |
 **Inherits** | `ULimenToggleSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenHintsSetting` is a toggle setting for tutorial or hint messages. Its configured manager class identifies the hints manager to control, and its apply implementation resolves the active world's authoritative `ALimenGameModeBase`, asks that game mode for the configured manager, and enables or disables hints to match the selected setting value.

The setting does not construct a world, game mode, or hints manager. If any of those runtime objects is unavailable, applying the setting has no effect. This keeps the setting's option state separate from the gameplay manager that actually displays hints.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `HintsManagerClass` | `TSubclassOf<ALimenHintsManager>` | `ALimenHintsManager::StaticClass()` | `EditAnywhere, Category="Hints Setting"`; protected | Class passed to the game mode's `GetManager<ALimenHintsManager>` lookup to select which hints manager is affected. |

## Functions

### `ULimenHintsSetting`

```cpp
ULimenHintsSetting();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets the inherited development identifier to `setting_tutorialmsg`, category to `General`, display name to `Tutorial Messages`, and description to `Whether to display tutorial (hint) messages.` It sets enabled/disabled descriptions to `Enables hints.` and `Disables hints.`, then assigns `ALimenHintsManager::StaticClass()` as the default manager class.

### `ApplySettingImplementation`

```cpp
virtual void ApplySettingImplementation(const bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override.
* **Parameters:**
  * `bUserRequest` — Indicates request origin to the base contract; this implementation does not inspect it.
* **Returns:** Nothing.
* **Behavior:** Checks that `HintsManagerClass` is non-null. It returns if the setting has no world, if `GetAuthGameMode<ALimenGameModeBase>()` returns no game mode, or if the game mode cannot provide the requested hints manager. When the manager is found, it calls `EnableHints()` if `UnFormatSetting(GetCurrentValue())` is true and `DisableHints()` otherwise. It does not call the superclass implementation.

## Delegates & Events

This class declares no delegates or events.

## Lifecycle & Usage Notes

This setting needs a world with an authoritative `ALimenGameModeBase` and a hints manager obtainable through that game mode at the time it is applied. It has no effect in contexts where those runtime objects are absent, including worlds without the expected game mode. The manager class is editor-configurable, but the setting only looks up an existing manager and does not create one. The request-origin argument has no effect in this implementation.

## Related

* [Tutorial Messages](limen-game-settings-system-hints.md)
* [Quick Start: Tutorial Messages](limen-game-settings-quickstart-hints.md)
* [Module Overview](limen-game-settings-overview.md)