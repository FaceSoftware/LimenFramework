# ULimenDialogueSubsystem

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Header** | `#include "Subsystems/LimenDialogueSubsystem.h"` |
**Inherits** | `UWorldSubsystem` |
**Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenDialogueSubsystem` is the world-scoped coordinator for dialogue sessions. It creates the configured dialogue player and subtitle widget for each accepted data table, schedules playback and subtitle display using world timers, retains session objects while they are active, and broadcasts completion. It also maintains a weak registry mapping speaker IDs to world actor components. Use the subsystem to start or stop a session and to access the speaker registry; implement actual playback in a concrete subclass of [`UDialoguePlayerBase`](limen-subtitles-api-udialogue-player-base.md).

The subsystem does not itself produce audio or define a concrete subtitle layout. It reads its player, widget, and delay settings once during `Initialize`; it creates the display widget in `OnWorldBeginPlay`. A separate instance is owned by each world.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnDialogueEnd` | `FDialogueEventData` | Empty delegate | `BlueprintAssignable` | Broadcast with the session's data table after a player finishes and the subsystem removes that session's managed state. |

## Functions

### `ULimenDialogueSubsystem`
```cpp
ULimenDialogueSubsystem();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Initializes the two delay values to zero. The configured classes and project settings are copied in `Initialize`.

### `Initialize`
```cpp
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
```
* **Specifiers:** C++ override
* **Parameters:** `Collection` — the engine subsystem collection.
* **Returns:** Nothing.
* **Behavior:** Calls the base implementation, clears the teardown flag, and copies the display-widget class, subtitle-widget class, player class, and both delay values from `ULimenSubtitlesDeveloperSettings`. Later changes to those settings are not re-read by this subsystem instance.

### `Deinitialize`
```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Marks the subsystem as deinitialized, clears its timers, stops and finishes the retained players, empties per-session state and speaker registrations, removes the display widget from its parent, then calls the base implementation. Further `PlayDialogue` and registration requests are rejected where they check the teardown flag.

### `RegisterSpeaker`
```cpp
bool RegisterSpeaker(const FName SpeakerId, UActorComponent* SpeakerComponent);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** `SpeakerId` — non-`None`, unique identifier; `SpeakerComponent` — valid component to associate with it.
* **Returns:** `true` when the mapping is added; `false` for a deinitialized subsystem, `None` ID, invalid component, or an ID that already resolves to a registered component.
* **Behavior:** Stores a weak reference and logs successful registration. The subsystem does not keep the component alive.

### `GetSpeakerComponent`
```cpp
UActorComponent* GetSpeakerComponent(const FName SpeakerId) const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** `SpeakerId` — the ID to look up.
* **Returns:** The currently valid component, or `nullptr` if the ID is absent or its weak reference is no longer valid.
* **Behavior:** Looks up the speaker map without modifying it.

### `GetSpeakerComponent<T>`
```cpp
template<typename T>
T* GetSpeakerComponent(const FName& SpeakerId) const;
```
* **Specifiers:** C++ template only
* **Parameters:** `SpeakerId` — the ID to look up.
* **Returns:** The result cast to `T`, or `nullptr` if the mapping is absent. `CastChecked` uses `ECastCheckedType::NullAllowed`, so a non-null component of the wrong type triggers the checked-cast failure.
* **Behavior:** Delegates lookup to the non-template overload and casts the result.

### `StopDialogue`
```cpp
void StopDialogue(const FGuid& DialogueId);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** `DialogueId` — the player/session ID returned by `PlayDialogue`.
* **Returns:** Nothing.
* **Behavior:** Finds the active player by its GUID. If found, calls `StopDialogue` and `FinishPlayDialogue` on it and completes subsystem cleanup; an unknown ID is ignored.

### `BP_PlayDialogue`
```cpp
FGuid BP_PlayDialogue(const UDataTable* InDialogueData, const FDialogueEndEvent OnFinished);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, DisplayName="Play Dialogue")`; the return pin is displayed as `Dialogue Id`.
* **Parameters:** `InDialogueData` — a data table whose row struct derives from `FLimenDialogueCue`; `OnFinished` — optional dynamic callback invoked when this session finishes.
* **Returns:** The new player's GUID, or an invalid GUID when the table, row type, world, player class, or subsystem state does not permit starting the session.
* **Behavior:** Adapts the dynamic delegate to the native callback overload. The delegate is executed only if bound.

### `PlayDialogue` (native completion callback)
```cpp
FGuid PlayDialogue(const UDataTable* InDialogueData, const TFunction<void()>& OnFinished);
```
* **Specifiers:** C++ only
* **Parameters:** `InDialogueData` — the validated dialogue cue table; `OnFinished` — callback to invoke on completion.
* **Returns:** The session GUID, or an invalid GUID when session creation fails.
* **Behavior:** Starts a session through the no-callback overload. If the callback is set, it records it against the player GUID while that player remains active. If the player has already completed synchronously, it invokes the callback immediately instead.

### `PlayDialogue` (no callback)
```cpp
FGuid PlayDialogue(const UDataTable* InDialogueData);
```
* **Specifiers:** C++ only
* **Parameters:** `InDialogueData` — a non-null table whose row struct derives from `FLimenDialogueCue`.
* **Returns:** The new player's GUID, or an invalid GUID if the subsystem is deinitialized, the table is invalid, the configured player class is missing/abstract, or there is no world.
* **Behavior:** Creates and retains the configured player, binds its finish event, optionally creates a subtitle widget and assigns the table, and retains the session data. It starts player playback and subtitle display immediately when their respective delays are non-finite or non-positive; positive delays are scheduled on the world timer manager. Missing subtitle-widget configuration does not prevent dialogue playback.

### `UnregisterSpeaker`
```cpp
void UnregisterSpeaker(const FName SpeakerId);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** `SpeakerId` — the mapping key to remove.
* **Returns:** Nothing.
* **Behavior:** Removes that key from the registry; removing an absent key has no effect.

### `UnregisterAllSpeakers`
```cpp
void UnregisterAllSpeakers();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empties the speaker registry.

### `OnWorldBeginPlay`
```cpp
virtual void OnWorldBeginPlay(UWorld& InWorld) override;
```
* **Specifiers:** Protected C++ override
* **Parameters:** `InWorld` — the world entering play.
* **Returns:** Nothing.
* **Behavior:** Calls the base implementation, synchronously loads the configured soft display-widget class when set, creates the widget for this world, and shows it if creation succeeds.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnDialogueEnd` | `FDialogueEventData(const UDataTable* DialogueData)` | `DialogueFinished` broadcasts after a known player completes, session-owned timers/widget state are cleaned up, and the player is removed. Registered per-session callbacks run after this broadcast. |

## Lifecycle & Usage Notes

The engine creates one subsystem per world. Settings are snapshotted in `Initialize`, the display widget is created at world begin play, and world timer handles drive delays. `Deinitialize` stops sessions and releases registered/session state; callers should not retain world-scoped assumptions after teardown. `PlayDialogue` validates the row struct but does not sort table rows; [`ULimenSubtitle`](limen-subtitles-api-ulimen-subtitle.md) displays rows in the order returned by the data table.

```cpp
if (UWorld* World = GetWorld())
{
    if (ULimenDialogueSubsystem* Subsystem = World->GetSubsystem<ULimenDialogueSubsystem>())
    {
        const FGuid DialogueId = Subsystem->PlayDialogue(DialogueCueTable);
        if (DialogueId.IsValid())
        {
            // Retain DialogueId to stop this session later.
        }
    }
}
```

## Related
* [Dialogue Playback](limen-subtitles-system-dialogue-playback.md)
* [Quick Start: Dialogue Playback](limen-subtitles-quickstart-dialogue-playback.md)
* [`FDialogueEventData`](limen-subtitles-api-fdialogue-event-data.md)
* [`FDialogueEndEvent`](limen-subtitles-api-fdialogue-end-event.md)
* [`UDialoguePlayerBase`](limen-subtitles-api-udialogue-player-base.md)