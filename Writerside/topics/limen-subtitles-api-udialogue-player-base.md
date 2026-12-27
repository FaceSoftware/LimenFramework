# UDialoguePlayerBase

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Header** | `#include "DialoguePlayer/DialoguePlayerBase.h"` |
**Inherits** | `UObject` |
**Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`UDialoguePlayerBase` is the abstract playback adapter owned by `ULimenDialogueSubsystem`. A project subclasses it to implement audio playback or another dialogue output mechanism; the base class stores the current table weakly, assigns a stable GUID to the player instance, and exposes a native multicast completion signal. The subsystem requires a configured non-abstract subclass to start a dialogue session.

The base implementation does not play audio. A subclass should call `FinishPlayDialogue` when its playback finishes and implement cancellation behavior in `StopDialogue` if stopping the underlying playback requires additional work.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| — | — | — | — | The class exposes no public or protected member variables. Its dialogue table, finish state, player ID, and event are private implementation state. |

## Functions

### `UDialoguePlayerBase`
```cpp
UDialoguePlayerBase();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Assigns a newly generated `FGuid` to this player instance.

### `BeginDestroy`
```cpp
virtual void BeginDestroy() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls `UObject::BeginDestroy`. If `PlayDialogue` set the completion state, it runs `ensureMsgf` on the contained state and reports a diagnostic if it is still unfinished. It does not finish the session automatically.

### `PlayDialogue`
```cpp
virtual void PlayDialogue(const UDataTable* InDialogueData);
```
* **Specifiers:** C++ virtual; override in a concrete player to start actual playback.
* **Parameters:** `InDialogueData` — the table supplied by the subsystem.
* **Returns:** Nothing.
* **Behavior:** Sets the base completion state to unfinished and stores a weak reference to the supplied table. The base method itself performs no media or subtitle work.

### `FinishPlayDialogue`
```cpp
virtual void FinishPlayDialogue();
```
* **Specifiers:** C++ virtual
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Does nothing if no playback state has been set or it is already finished. Otherwise marks the current session finished and broadcasts `OnDialogueFinished` once with this player. The subsystem subscribes to this event for cleanup.

### `StopDialogue`
```cpp
virtual void StopDialogue();
```
* **Specifiers:** C++ virtual
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The base implementation calls `FinishPlayDialogue`; a concrete player should override it when it must also stop its own playback resource.

### `SubscribeToFinishEvent`
```cpp
template<typename UserClass>
void SubscribeToFinishEvent(UserClass* Object,
    typename TMemFunPtrType<false, UserClass, void(UDialoguePlayerBase*)>::Type InFunc);
```
* **Specifiers:** C++ template only
* **Parameters:** `Object` — subscriber object; `InFunc` — member function accepting this player pointer.
* **Returns:** Nothing.
* **Behavior:** Adds the bound UObject member function to the native `OnDialogueFinished` multicast delegate.

### `GetDialogueData`
```cpp
const UDataTable* GetDialogueData() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The table retained weakly for the current player session, or `nullptr` if the reference is no longer valid.
* **Behavior:** Returns the weak table reference without changing player state.

### `GetPlayerId`
```cpp
FGuid GetPlayerId() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** This player's GUID, generated in the constructor.
* **Behavior:** Returns the identifier used by the subsystem to locate and stop a session.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `FDialogueEvent` / `OnDialogueFinished` | `void(UDialoguePlayerBase* DialoguePlayer)` | `FinishPlayDialogue` broadcasts only on the first finish call after `PlayDialogue` begins a session. The event is private; subscribe with `SubscribeToFinishEvent`. |

## Lifecycle & Usage Notes

The subsystem creates a player UObject and retains it strongly while its session is active. The data table reference stored inside the player is weak; the subsystem separately retains the session's table. Implementations should complete each started session through `FinishPlayDialogue` so the subsystem can release its player and broadcast completion. `StopDialogue` in the base class only signals completion; it cannot cancel an external audio resource by itself. Destruction with a started but unfinished session triggers an `ensure` diagnostic rather than completing the session.

## Related
* [Dialogue Playback](limen-subtitles-system-dialogue-playback.md)
* [Quick Start: Dialogue Playback](limen-subtitles-quickstart-dialogue-playback.md)
* [`FDialogueEvent`](limen-subtitles-api-fdialogue-event.md)
* [`ULimenDialogueSubsystem`](limen-subtitles-api-ulimen-dialogue-subsystem.md)