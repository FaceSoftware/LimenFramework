# FLimenDialogueCue

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Header** | `#include "Structs/SubtitleCoreStructs.h"` |
**Inherits** | `FTableRowBase` |
**Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FLimenDialogueCue` is a data-table row describing the timing, displayed speaker label, text, colors, and speaker ID for one subtitle cue. The dialogue subsystem accepts only tables whose row struct derives from this type. `ULimenSubtitle` reads the rows and sends each current row to its Blueprint `SubtitleCueSet` event; the base widget does not itself render these fields.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `StartTime` | `float` | `0.f` | `EditAnywhere, BlueprintReadWrite` | Cue start time in seconds. The subtitle widget uses the first row's start time as the initial delay. |
| `EndTime` | `float` | `0.f` | `EditAnywhere, BlueprintReadWrite` | Cue end time in seconds. Duration is calculated as `EndTime - StartTime`; the gap to the next row is calculated from this end time. |
| `SpeakerDisplayName` | `FText` | `FText::FromString("Speaker")` | `EditAnywhere, BlueprintReadWrite` | Speaker label intended for display by the project widget. |
| `SpeakerTextColor` | `FColor` | `FColor::Cyan` | `EditAnywhere, BlueprintReadWrite` | Color intended for the displayed speaker label. |
| `SubtitleText` | `FText` | `FText::FromString("SubtitleText")` | `EditAnywhere, BlueprintReadWrite` | Text content intended for the subtitle display. |
| `SubtitleTextColor` | `FColor` | `FColor::White` | `EditAnywhere, BlueprintReadWrite` | Color intended for the subtitle text. |
| `SpeakerID` | `FName` | `NAME_None` | `EditAnywhere, BlueprintReadWrite` | Identifier for the associated speaker. The row struct itself does not resolve or validate this ID. |

## Functions

### `FLimenDialogueCue`
```cpp
FLimenDialogueCue() = default;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A row initialized with the field defaults listed above.
* **Behavior:** Uses the compiler-generated default construction behavior; it performs no timing, text, or speaker validation.

## Lifecycle & Usage Notes

Create a data table with `FLimenDialogueCue` as its row struct. The subtitle widget processes the rows in the order returned by the data table and assumes that each cue's timing values and the order of subsequent cues are suitable for playback; this struct does not clamp times or enforce chronological ordering. `SpeakerID` is data only here: speaker lookup is performed separately by the world subsystem.

## Related
* [Dialogue Playback](limen-subtitles-system-dialogue-playback.md)
* [Quick Start: Dialogue Playback](limen-subtitles-quickstart-dialogue-playback.md)
* [`ULimenSubtitle`](limen-subtitles-api-ulimen-subtitle.md)
* [`ULimenDialogueSubsystem`](limen-subtitles-api-ulimen-dialogue-subsystem.md)