# ULimenGameSettingsDeveloperSettings

 | |
 :--- | :--- |
 **Module** | `LimenGameSettings` |
 **Header** | `#include "Developer/LimenGameSettingsDeveloperSettings.h"` |
 **Inherits** | `ULimenModularSettingsSubsystemDeveloperSettings` |
 **Reflection** | `UCLASS(Config="Limen")` |

## Purpose & Role

`ULimenGameSettingsDeveloperSettings` provides the game-specific developer configuration consumed by `ULimenGameSettingsSubsystem`. The subsystem reads this default settings object to decide whether it should exist, whether storage is enabled in the editor, and which setting classes to instantiate. This class uses the `Limen` config namespace and sets the settings section label used by the modular settings framework.

The class declares no game-settings-specific data fields of its own; its configurable options are inherited from `ULimenModularSettingsSubsystemDeveloperSettings`. It customizes their presentation by assigning the inherited section name in its constructor.

## Properties

This class declares no own properties. Configuration fields are inherited from `ULimenModularSettingsSubsystemDeveloperSettings`; this module's subsystem reads the inherited `bUseSubsystem`, `bEnableSavesInEditor`, and `SettingsList` values.

## Functions

### `ULimenGameSettingsDeveloperSettings`

```cpp
ULimenGameSettingsDeveloperSettings();
```
* **Specifiers:** C++ only; defined inline in the public header.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Assigns `"Limen - Game Settings"` to the inherited `SectionName`, which identifies this settings section in the modular settings framework.

## Delegates & Events

This class declares no delegates or events.

## Lifecycle & Usage Notes

The subsystem obtains the class default object through `GetDefault<ULimenGameSettingsDeveloperSettings>()`; callers do not need to instantiate this developer-settings class manually. Its inherited config controls subsystem creation, editor persistence, and configured setting classes. The class itself has no implementation `.cpp` file; its only local behavior is the inline constructor.

## Related

* [Game Settings Subsystem](limen-game-settings-system-settings-subsystem.md)
* [Quick Start: Game Settings Subsystem](limen-game-settings-quickstart-settings-subsystem.md)
* [Module Overview](limen-game-settings-overview.md)