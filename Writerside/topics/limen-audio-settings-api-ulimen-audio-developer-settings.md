# ULimenAudioDeveloperSettings

 | |
 :--- | :--- |
 **Module** | `LimenAudioSettings` |
 **Header** | `#include "Developer/LimenAudioDeveloperSettings.h"` |
 **Inherits** | `ULimenModularSettingsSubsystemDeveloperSettings` |
 **Reflection** | `UCLASS(Config="Limen")` |

## Purpose & Role

`ULimenAudioDeveloperSettings` provides the Project Settings configuration section for the audio settings subsystem. It specializes the modular settings developer-settings base so the subsystem can read whether it should be created, whether it can save in editor, and which setting classes to instantiate.

The class itself adds no setting-list fields; those are inherited. Its constructor names the section **Limen - Audio Settings**, and the subsystem obtains the class default object to read the inherited configuration.

## Functions

### `ULimenAudioDeveloperSettings`

```cpp
ULimenAudioDeveloperSettings();
```
* **Specifiers:** `C++ constructor`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets the inherited `SectionName` to `Limen - Audio Settings`, which is the section label used for this developer configuration.

## Lifecycle & Usage Notes

The subsystem reads this type's class default object when deciding whether it should exist, determining editor-save behavior, and loading configured settings. Configure the inherited options in the **Limen - Audio Settings** Project Settings section. The class has no delegates or additional lifecycle callbacks.

## Related
* [Audio Settings Subsystem](limen-audio-settings-system-settings-subsystem.md)
* [Quick Start](limen-audio-settings-quickstart-settings-subsystem.md)
* [Module Overview](limen-audio-settings-overview.md)