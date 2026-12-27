# FDialogueEventData

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Header** | `#include "Subsystems/LimenDialogueSubsystem.h"` |
**Inherits** | Dynamic multicast delegate |
**Reflection** | `DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam` |

## Purpose & Role

`FDialogueEventData` is the Blueprint-assignable completion notification type used by `ULimenDialogueSubsystem::OnDialogueEnd`. It communicates which data table belonged to a finished session, allowing listeners to react without owning or polling the subsystem's internal player list.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| — | — | — | — | The delegate type declares no properties. |

## Functions

This delegate type declares no functions of its own. Subscribers bind to the subsystem's `OnDialogueEnd` property.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `FDialogueEventData` | `void(const UDataTable* DialogueData)` | The subsystem broadcasts it from `DialogueFinished` after it has removed the active session and its retained widget/timer state. The callback receives the table associated with that player. |

## Lifecycle & Usage Notes

This is a dynamic multicast delegate, declared with one `const UDataTable*` parameter and exposed through a `BlueprintAssignable` property. It is an event type, not a player or data owner; the subsystem retains session data until completion.

## Related
* [Dialogue Playback](limen-subtitles-system-dialogue-playback.md)
* [Quick Start: Dialogue Playback](limen-subtitles-quickstart-dialogue-playback.md)
* [`ULimenDialogueSubsystem`](limen-subtitles-api-ulimen-dialogue-subsystem.md)