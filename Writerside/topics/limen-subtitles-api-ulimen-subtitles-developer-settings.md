# ULimenSubtitlesDeveloperSettings

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Header** | `#include "Developer/LimenSubtitlesDeveloperSettings.h"` |
**Inherits** | `UDeveloperSettings` |
**Reflection** | `UCLASS(Config=Limen)` |

## Purpose & Role

`ULimenSubtitlesDeveloperSettings` exposes the subtitle and dialogue class choices and timing delays through the project's developer settings. The world dialogue subsystem reads the class references and delays from the default settings object during `Initialize`, then uses those values for its lifetime. Configure a concrete dialogue player and suitable widget subclasses here; the settings class does not instantiate them itself.

The settings section is categorized under **Project Settings > Game > Limen Subtitles** and uses the `Limen` config name.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `SubtitlesDelay` | `float` | `0` | `EditAnywhere, Config, meta=(ClampMin="0")` | Delay in seconds before the subsystem adds a session's subtitle widget to the display. |
| `DialogueDelay` | `float` | `0` | `EditAnywhere, Config, meta=(ClampMin="0")` | Delay in seconds before the subsystem calls the player's `PlayDialogue`. |
| `SubtitleDisplayWidgetClass` | `TSubclassOf<ULimenSubtitleDisplay>` | None | `EditAnywhere, Config` | Class used to create the world-level subtitle display at world begin play. |
| `SubtitleWidgetClass` | `TSubclassOf<ULimenSubtitle>` | None | `EditAnywhere, Config` | Class instantiated for each dialogue table to show its cue sequence. |
| `DialoguePlayerClass` | `TSubclassOf<UDialoguePlayerBase>` | None | `EditAnywhere, Config` | Player class instantiated for each session. The subsystem rejects an unset or abstract class. |

## Functions

### `ULimenSubtitlesDeveloperSettings`
```cpp
ULimenSubtitlesDeveloperSettings();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Initializes both delays to zero and sets the editor category to `Game` and section name to `Limen Subtitles`.

### `GetContainerName`
```cpp
virtual FName GetContainerName() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** `Project`.
* **Behavior:** Places this settings section in the project settings container.

### `GetSectionText`
```cpp
virtual FText GetSectionText() const override;
```
* **Specifiers:** C++ override; available only when `WITH_EDITOR` is defined.
* **Parameters:** None.
* **Returns:** `FText` constructed from `SectionName` (`Limen Subtitles`).
* **Behavior:** Supplies the localized section title used by the editor settings UI.

## Lifecycle & Usage Notes

Set these config properties before the world subsystem initializes: its `Initialize` method copies the values and does not observe later edits for that instance. The two delay properties have a `ClampMin` metadata value of zero. The subsystem treats non-finite or non-positive delays as immediate playback/display. The implementation file defines no additional behavior beyond the inline methods in this header.

## Related
* [Dialogue Playback](limen-subtitles-system-dialogue-playback.md)
* [Quick Start: Dialogue Playback](limen-subtitles-quickstart-dialogue-playback.md)
* [`ULimenDialogueSubsystem`](limen-subtitles-api-ulimen-dialogue-subsystem.md)