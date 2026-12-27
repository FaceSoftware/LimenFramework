# Speaker Registry

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Entry Point** | `ULimenDialogueSpeakerComponent`, `ULimenDialogueSubsystem` |
**Dependencies** | `Engine`, `LimenCore` |

## Overview & Problem Solved

Dialogue data refers to voices by name, but sound has to come from a particular object in the level. The registry maps an `FName` speaker ID to a live `UActorComponent`, so that dialogue tables need no references to level actors.

A **speaker** is the thing that emits the sound, which is not necessarily a character. If a radio plays a conversation, the radio is the speaker. The people heard in the conversation are described by the cues in the dialogue table.

The registry only stores the mapping. The subsystem never reads it during playback, and `LimenSubtitles` never calls anything on the registered component. Using the mapping is the job of your [dialogue player](limen-subtitles-system-dialogue-playback.md) or gameplay code.

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`ULimenDialogueSpeakerComponent`](limen-subtitles-api-ulimen-dialogue-speaker-component.md) | Registers one tagged component of its owner on `BeginPlay`, and removes it on `EndPlay`. |
[`ULimenDialogueSubsystem`](limen-subtitles-api-ulimen-dialogue-subsystem.md) | Holds the map from speaker ID to a weak component pointer. |
[`FLimenDialogueCue`](limen-subtitles-api-flimen-dialogue-cue.md) | Its `SpeakerID` field lets a cue name the speaker it should come from. |

Two separate identifiers are configured on the speaker component:

Property | Type | Specifiers | Meaning |
:--- | :--- | :--- | :--- |
`SpeakerID` | `FName` | `EditAnywhere, BlueprintReadOnly` | The key used in the registry. |
`DialogueAudioComponentTag` | `FName` | `EditAnywhere, BlueprintReadOnly` | A component tag that selects which component of the owner is registered. |

The registered object is the tagged component, not the speaker component. It can be any `UActorComponent`, so an engine audio component and a middleware component both work.

## Lifecycle & Data Flow

### 1. Registration

`ULimenDialogueSpeakerComponent::BeginPlay` calls the virtual `RegisterSpeaker()`, which:

1. Stops if `SpeakerID` is `None`, the component is already registered, or there is no world.
2. Resolves the audio component with `GetDialogueAudioComponent()`.
3. Calls `ULimenDialogueSubsystem::RegisterSpeaker` and remembers whether it succeeded.

`GetDialogueAudioComponent()` searches the owner for components that carry `DialogueAudioComponentTag`:

Matches | Result |
:--- | :--- |
None, including when the tag is unset | `nullptr`, with no log. |
Exactly one | That component, cached as a weak pointer. |
More than one | `nullptr`, and an `ensureAlways` with the message `Unable to find dialogue audio component`. |

The subsystem rejects the registration and returns `false` if it has been deinitialized, the ID is `None`, the component is not valid, or a live component already holds the ID. The first registration wins, and no log is written for a rejection. An entry whose component has been destroyed counts as free. A successful registration logs `Registered new speaker with id: <ID>`.

A speaker component whose registration fails does not try again on its own.

### 2. Lookup

Function | Behavior |
:--- | :--- |
`GetSpeakerComponent(FName)` | Returns the component, or `nullptr` if the ID is unknown or the component is gone. Callable from Blueprint. |
`GetSpeakerComponent<T>(FName)` | C++ only. Same lookup with `CastChecked<T>`, which allows null but asserts on a wrong type. |

### 3. Removal

`ULimenDialogueSpeakerComponent::EndPlay` calls `UnRegisterSpeaker()`. It acts only if this component's registration succeeded, and removes the entry only if the registry still holds this component's audio component. A speaker that was rejected as a duplicate therefore cannot remove the original.

`UnregisterSpeaker(ID)` and `UnregisterAllSpeakers()` on the subsystem remove entries without any ownership check. `Deinitialize` empties the map.

### Playing through a speaker component

`ULimenDialogueSpeakerComponent::PlayDialogue(Table, OnDialogueEnd)` is a Blueprint-callable shortcut to `ULimenDialogueSubsystem::BP_PlayDialogue`. Note that:

- It does not pass `SpeakerID` or the audio component to the session. The cues decide which speakers are used.
- It works whether or not the component is registered.
- It discards the session ID, so you cannot stop that session. Call the subsystem directly if you need to.

## Decoupling & Extension Points

- **Virtual `RegisterSpeaker()` / `UnRegisterSpeaker()`** (protected) can be overridden to change when or how a speaker registers. Call `Super` to keep the internal registration flag correct.
- **`SetSpeakerID(FName)`** assigns an ID in C++, for example on a spawned actor. It must be called before registration. Calling it on a registered component fails a `check`.
- **`DialogueAudioComponentTag`** has no setter. Set it in the Details panel, or in the constructor of a subclass.
- **Direct registration.** Any object can call `RegisterSpeaker` on the subsystem without using the speaker component. The caller is then responsible for unregistering.

## Limitations & Edge Cases

- One component per ID. There is no way to register several emitters under one name.
- An audio component that is added after the speaker's `BeginPlay` is not picked up.
- The registry is per world, is not replicated, and is intended for game-thread use.
- The `ensure` message for several matching components says that the component could not be found. The actual cause is that the tag is not unique on the actor.

## Related

* [Quick Start: Speaker Registry](limen-subtitles-quickstart-speaker-registry.md)
* [Dialogue Playback](limen-subtitles-system-dialogue-playback.md)
* [Module Overview](limen-subtitles-overview.md)
