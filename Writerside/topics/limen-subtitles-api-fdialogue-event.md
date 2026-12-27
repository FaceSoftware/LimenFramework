# FDialogueEvent

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Header** | `#include "DialoguePlayer/DialoguePlayerBase.h"` |
**Inherits** | Native multicast delegate |
**Reflection** | `DECLARE_MULTICAST_DELEGATE_OneParam` |

## Purpose & Role

`FDialogueEvent` is the native C++ multicast event type used internally by `UDialoguePlayerBase` to notify listeners that a player completed its current session. It carries the player pointer so a subscriber can identify which player finished. The event is not a reflected Blueprint property; the base class provides `SubscribeToFinishEvent` for UObject member-function subscribers.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| — | — | — | — | The delegate type declares no properties. |

## Functions

This delegate type declares no functions of its own. Subscribe through `UDialoguePlayerBase::SubscribeToFinishEvent`.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `FDialogueEvent` | `void(UDialoguePlayerBase* DialoguePlayer)` | The player broadcasts it from `FinishPlayDialogue` once for a session whose completion state is set to unfinished. |

## Lifecycle & Usage Notes

The subsystem binds to this native event when it creates a player. A player subclass should use the base `FinishPlayDialogue` implementation to notify that binding; repeated calls after finishing do not broadcast again.

## Related
* [Dialogue Playback](limen-subtitles-system-dialogue-playback.md)
* [Quick Start: Dialogue Playback](limen-subtitles-quickstart-dialogue-playback.md)
* [`UDialoguePlayerBase`](limen-subtitles-api-udialogue-player-base.md)