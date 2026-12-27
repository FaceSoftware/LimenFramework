# FDialogueEndEvent

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Header** | `#include "Subsystems/LimenDialogueSubsystem.h"` |
**Inherits** | Dynamic single-cast delegate |
**Reflection** | `DECLARE_DYNAMIC_DELEGATE` |

## Purpose & Role

`FDialogueEndEvent` is the parameterless Blueprint-compatible callback accepted by `ULimenDialogueSubsystem::BP_PlayDialogue`. It lets a Blueprint caller provide a per-session completion action without subscribing to the subsystem-wide event. The subsystem adapts the delegate to its native completion callback and uses `ExecuteIfBound`, so an unbound delegate is harmless.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| — | — | — | — | The delegate type declares no properties. |

## Functions

This delegate type declares no functions of its own. `BP_PlayDialogue` invokes its bound target through `ExecuteIfBound` when the session completes.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `FDialogueEndEvent` | `void()` | The callback passed to `BP_PlayDialogue` is executed after the associated dialogue finishes. If player completion occurs synchronously before the callback is recorded, the subsystem's native callback overload invokes it immediately. |

## Lifecycle & Usage Notes

The delegate has no parameters and is copied into the subsystem's callback closure. It does not replace the global `OnDialogueEnd` notification, which includes the completed data table.

## Related
* [Dialogue Playback](limen-subtitles-system-dialogue-playback.md)
* [Quick Start: Dialogue Playback](limen-subtitles-quickstart-dialogue-playback.md)
* [`ULimenDialogueSubsystem`](limen-subtitles-api-ulimen-dialogue-subsystem.md)