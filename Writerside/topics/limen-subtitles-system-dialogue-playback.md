# Dialogue Playback

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Entry Point** | `ULimenDialogueSubsystem` |
**Dependencies** | `Engine`, `DeveloperSettings`, `LimenCore`, `LimenWidgets`, `UMG`, `LimenThreadPool` (declared private) |

## Overview & Problem Solved

A line of dialogue usually involves several things that must start and end together: the voice audio, the subtitle text, a delay before either of them, and whatever gameplay code is waiting for the line to end. This system treats all of that as one **dialogue session**, identified by an `FGuid`.

The subsystem owns the session. It does not know how to produce sound. That job belongs to a `UDialoguePlayerBase` subclass that you write and select in Project Settings, so the same gameplay code works with engine audio, middleware, or a silent placeholder.

Use this system when gameplay code needs to start dialogue and react when it ends. If you only need timed text on screen, with no session or completion event, you can drive the [Subtitle Display](limen-subtitles-system-subtitle-display.md) directly.

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`ULimenDialogueSubsystem`](limen-subtitles-api-ulimen-dialogue-subsystem.md) | `UWorldSubsystem` that creates sessions, applies delays, stops sessions, and reports completion. |
[`UDialoguePlayerBase`](limen-subtitles-api-udialogue-player-base.md) | Abstract per-session object. Your subclass produces the output and calls `FinishPlayDialogue()` when done. |
[`FDialogueEvent`](limen-subtitles-api-fdialogue-event.md) | Native delegate through which a player reports that it has finished. |
[`FLimenDialogueCue`](limen-subtitles-api-flimen-dialogue-cue.md) | Row struct for dialogue tables. |
[`ULimenSubtitlesDeveloperSettings`](limen-subtitles-api-ulimen-subtitles-developer-settings.md) | Selects the player and widget classes and the two delays. |
[`FDialogueEventData`](limen-subtitles-api-fdialogue-event-data.md) | Type of `OnDialogueEnd`, broadcast for every session that ends during play. |
[`FDialogueEndEvent`](limen-subtitles-api-fdialogue-end-event.md) | Per-call Blueprint callback. |

### Dialogue tables

A table's row struct must be `FLimenDialogueCue` or a struct derived from it. Derive your own row struct to carry data such as a sound asset for your player.

Field | Type | Default | Meaning |
:--- | :--- | :--- | :--- |
`StartTime` | `float` | `0.0` | Seconds, measured from when the subtitle widget is added to the display. |
`EndTime` | `float` | `0.0` | Seconds, on the same timeline. |
`SpeakerDisplayName` | `FText` | `"Speaker"` | Name shown for the person talking. |
`SpeakerTextColor` | `FColor` | `Cyan` | Color for the name. |
`SubtitleText` | `FText` | `"SubtitleText"` | The line. |
`SubtitleTextColor` | `FColor` | `White` | Color for the line. |
`SpeakerID` | `FName` | `None` | Identifier that a player can look up in the [Speaker Registry](limen-subtitles-system-speaker-registry.md). |

The subsystem only checks the row struct. It does not read any cue fields.

## Lifecycle & Data Flow

### 1. Initialization

`ULimenDialogueSubsystem::Initialize` copies the five developer settings into the subsystem. `OnWorldBeginPlay` then creates the display widget, if a display class is configured, and calls `ShowWidget()` on it.

### 2. Starting a session

There are three entry points:

Function | Blueprint | Completion notification |
:--- | :--- | :--- |
`PlayDialogue(Table)` | No | `OnDialogueEnd` only. |
`PlayDialogue(Table, TFunction<void()>)` | No | `OnDialogueEnd`, then your function. |
`BP_PlayDialogue(Table, FDialogueEndEvent)` | Yes, as **Play Dialogue** | `OnDialogueEnd`, then your event. |

All three return the session's `FGuid`. An invalid `FGuid` means that nothing started:

Condition | Log output |
:--- | :--- |
The subsystem has been deinitialized. | None. |
The table is null, has no row struct, or the row struct is not a `FLimenDialogueCue`. | `LogLimen` error: `Invalid subtitle struct.` |
`DialoguePlayerClass` is unset or abstract, or there is no world. | None. |

A rejected request never invokes the completion callback.

For an accepted request, `PlayDialogue`:

1. Creates a new player, with the subsystem as its outer, and subscribes to its finish event.
2. Creates a subtitle widget, if `SubtitleWidgetClass` is set, and gives it the table.
3. Stores strong references to the player, widget, and table.
4. Calls the player's `PlayDialogue`, immediately or after `DialogueDelay`.
5. Adds the widget to the display, immediately or after `SubtitlesDelay`.

The two delays run independently, both from the time of the request. A delay that is zero, negative, or not finite means "immediately". When both are immediate, the player starts before the subtitle widget is added.

If the player finishes synchronously inside its own `PlayDialogue` and `DialogueDelay` is zero, the session is already gone at step 5 and no subtitles are shown. The callback overloads detect this and call your function before returning. `OnDialogueEnd` has also already fired at that point, before you have received the ID.

Any number of sessions can run at once, including several of the same table. There is no queue, priority, or automatic interruption.

### 3. Finishing

A session ends when its player calls `FinishPlayDialogue()`. The subsystem then:

1. Takes the session's record and clears both delay timers.
2. Calls `RemoveSubtitle` on the display, which cuts off any remaining cues.
3. Releases the player.
4. Broadcasts `OnDialogueEnd` with the table.
5. Invokes the callback registered for that session ID.

The session and its callback are taken out of the subsystem's lists before anything is broadcast, so a handler can start another dialogue.

The player alone decides how long a session lasts. Cue times do not end it, and a player that never finishes leaves the session active until the world is torn down.

`FinishPlayDialogue()` does nothing if the player has never started or has already finished, so completion is reported once.

### 4. Stopping

`StopDialogue(Id)` calls the player's `StopDialogue()` and `FinishPlayDialogue()`, then runs the finishing steps itself. Unknown or finished IDs are ignored.

Stopping counts as completion: `OnDialogueEnd` and the session's callback **do** fire. This also applies to a session that is still waiting for `DialogueDelay`. In that case the player's `StopDialogue()` runs although `PlayDialogue` never did, and the player's own finish event does not fire.

### 5. Teardown

`Deinitialize`:

1. Rejects further requests.
2. Clears the subsystem's timers, so delayed sessions never start.
3. Calls `StopDialogue()` and `FinishPlayDialogue()` on each active player.
4. Discards all session records, speaker registrations, and callbacks.
5. Removes the display widget.

Teardown does **not** broadcast `OnDialogueEnd` or invoke per-session callbacks. It also does not call `RemoveSubtitle` for active sessions; a subtitle widget clears its own cue timers when it is destroyed.

## Decoupling & Extension Points

### Writing a dialogue player

`UDialoguePlayerBase` is not exposed to Blueprint, so players are written in C++.

Member | Override | Contract |
:--- | :--- | :--- |
`PlayDialogue(const UDataTable*)` | Yes | Call `Super` first. It marks the session as running and records the table. |
`StopDialogue()` | Yes | Stop your output, then call `Super`, which finishes the session. It may be called before `PlayDialogue`. |
`FinishPlayDialogue()` | Optional | Call it when output ends. If you override it, call `Super`. |
`SubscribeToFinishEvent(Object, Method)` | — | Adds a native `UObject` listener. |
`GetDialogueData()` | — | The current table, or `nullptr`. |
`GetPlayerId()` | — | The session ID, generated in the constructor. |

Inside a player, `GetTypedOuter<ULimenDialogueSubsystem>()` returns the owning subsystem, which gives access to the world and the speaker registry.

`DialoguePlayerClass` is a single project-wide setting. All sessions in a world use the same class.

## Limitations & Edge Cases

- **Game thread only.** Player and session containers have no synchronization.
- **Local only.** Nothing is replicated. Each machine must start its own sessions.
- **No pause or seek.** A session can only be started and stopped.
- **`OnDialogueEnd` carries the table, not the session ID.** Use a per-call callback to tell concurrent sessions of one table apart.
- **Early finish cuts subtitles.** If the player finishes before the last cue ends, the remaining cues are dropped.
- **Subtitles before world play are dropped.** The display does not exist until `OnWorldBeginPlay`.
- **Unfinished players are reported.** `UDialoguePlayerBase::BeginDestroy` raises an `ensureMsgf` if a player was started but never finished. A player that was never started is not reported.

## Related

* [Quick Start: Dialogue Playback](limen-subtitles-quickstart-dialogue-playback.md)
* [Speaker Registry](limen-subtitles-system-speaker-registry.md)
* [Subtitle Display](limen-subtitles-system-subtitle-display.md)
* [Module Overview](limen-subtitles-overview.md)
