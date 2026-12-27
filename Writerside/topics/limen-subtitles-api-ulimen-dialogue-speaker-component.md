# ULimenDialogueSpeakerComponent

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Header** | `#include "Components/LimenDialogueSpeakerComponent.h"` |
**Inherits** | `UActorComponent` |
**Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenDialogueSpeakerComponent` associates an actor with a speaker identifier and registers a tagged actor component as that speaker's audio/output component in the current world's `ULimenDialogueSubsystem`. The speaker may be a radio or other device rather than a character; the dialogue cue table identifies speakers independently. Use this component to make an actor discoverable by speaker ID and to request dialogue playback from its world subsystem.

It does not produce sound or select an individual voice within a table. Registration happens at `BeginPlay` and is removed at `EndPlay`; the registered output component is found on the owning actor by component tag.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `SpeakerID` | `FName` | `NAME_None` | `EditAnywhere, BlueprintReadOnly` | Key used when registering this speaker in the world subsystem. An unset ID prevents registration. |
| `DialogueAudioComponentTag` | `FName` | `NAME_None` | `EditAnywhere, BlueprintReadOnly` | Tag used to find the actor component that should emit the dialogue. Exactly one matching component is required for a non-null result. |

## Functions

### `ULimenDialogueSpeakerComponent`
```cpp
ULimenDialogueSpeakerComponent();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Disables component ticking, enables auto-activation, and initializes registration state as false.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the base implementation, then attempts to register this component if it has an ID, a world, and an available dialogue subsystem.

### `EndPlay`
```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** C++ override
* **Parameters:** `EndPlayReason` — engine reason for ending play.
* **Returns:** Nothing.
* **Behavior:** Attempts to unregister this component before calling the base implementation.

### `GetDialogueAudioComponent`
```cpp
UActorComponent* GetDialogueAudioComponent() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The cached tagged component, or `nullptr` if the owner is absent or there are no matching components. If multiple matches are found, `ensureAlwaysMsgf` fails and the method returns `nullptr`.
* **Behavior:** Reuses a valid weak cache; otherwise asks the owner for components with `DialogueAudioComponentTag` and caches the sole match weakly.

### `SetSpeakerID`
```cpp
void SetSpeakerID(const FName& NewSpeakerID);
```
* **Specifiers:** C++ only
* **Parameters:** `NewSpeakerID` — the new speaker key.
* **Returns:** Nothing.
* **Behavior:** Uses `check` to require that this component is not currently registered, then assigns the ID. It does not update the subsystem registration itself.

### `GetSpeakerID`
```cpp
const FName& GetSpeakerID() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A const reference to `SpeakerID`.
* **Behavior:** Returns the component's configured speaker identifier.

### `PlayDialogue`
```cpp
void PlayDialogue(const UDataTable* InDialogueData, const FDialogueEndEvent OnDialogueEnd);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** `InDialogueData` — dialogue cue table; `OnDialogueEnd` — optional parameterless completion delegate.
* **Returns:** Nothing.
* **Behavior:** If a world and dialogue subsystem are available, forwards the table and callback to `BP_PlayDialogue`; otherwise it returns without invoking the callback. It does not require this component to have successfully registered as a speaker.

### `RegisterSpeaker`
```cpp
virtual void RegisterSpeaker();
```
* **Specifiers:** Protected C++ virtual
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Returns early for a `None` ID, an existing local registration, or a missing world/subsystem. Otherwise registers the ID with the result of `GetDialogueAudioComponent` and records whether the subsystem accepted it.

### `UnRegisterSpeaker`
```cpp
virtual void UnRegisterSpeaker();
```
* **Specifiers:** Protected C++ virtual
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Returns if not locally registered; otherwise clears the local registration flag, then checks the world, subsystem, and whether the subsystem's current component for this ID is still this component's resolved audio component before removing the mapping.

## Delegates & Events

The class declares no delegates or events. Its `PlayDialogue` method forwards the supplied `FDialogueEndEvent` to the subsystem.

## Lifecycle & Usage Notes

Registration is attempted from `BeginPlay`; configure `SpeakerID` and tag the intended output component before then. The actor should have exactly one component matching `DialogueAudioComponentTag`. `SetSpeakerID` is guarded by a runtime `check` while registered; changing the ID after registration is not supported without first unregistering. The subsystem stores the output component weakly.

## Related
* [Speaker Registry](limen-subtitles-system-speaker-registry.md)
* [Quick Start: Speaker Registry](limen-subtitles-quickstart-speaker-registry.md)
* [`ULimenDialogueSubsystem`](limen-subtitles-api-ulimen-dialogue-subsystem.md)