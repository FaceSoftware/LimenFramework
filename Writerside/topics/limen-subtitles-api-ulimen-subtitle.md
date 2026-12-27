# ULimenSubtitle

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Header** | `#include "UMG/LimenSubtitle.h"` |
**Inherits** | `ULimenWidget` |
**Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`ULimenSubtitle` is the abstract widget that reads `FLimenDialogueCue` rows from a data table and presents them one at a time according to their start and end times. A project derives a Widget Blueprint from it and implements `SubtitleCueSet` to populate its visual elements. The subsystem creates and configures a widget for a dialogue session; `ULimenSubtitleDisplay` hosts it and listens for its completion event.

The widget schedules timers through its world and uses the table's row order as the cue order. It does not sort by `StartTime`, validate timing ranges, or render the cue fields itself.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnSubtitleFinish` | `FSubtitleDelegate` | Empty delegate | C++ public member; no `UPROPERTY` specifier | Native multicast notification broadcast with this widget when cue advancement passes the final row or encounters a null current row. |
| `SubtitleData` | `TStrongObjectPtr<const UDataTable>` | Empty | Protected C++ member | Strongly retains the table backing this sequence while the widget uses its row pointers. |

## Functions

### `ULimenSubtitle`
```cpp
explicit ULimenSubtitle(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ only
* **Parameters:** `ObjectInitializer` — Unreal object initializer.
* **Returns:** Nothing.
* **Behavior:** Initializes the cue index to zero and sets this widget's level to 21.

### `NativeConstruct`
```cpp
virtual void NativeConstruct() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the base implementation and hides the widget.

### `BeginDestroy`
```cpp
virtual void BeginDestroy() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** If a world is still available, clears the current-cue and next-cue timers, then calls the base implementation.

### `SetSubtitleData`
```cpp
void SetSubtitleData(const UDataTable* InSubtitleData);
```
* **Specifiers:** C++ only
* **Parameters:** `InSubtitleData` — table containing rows compatible with `FLimenDialogueCue`.
* **Returns:** Nothing.
* **Behavior:** Ignores `nullptr` without changing the existing sequence. For a non-null table, stops pending cue timers if a world is available, clears the previous row pointers, resets the cue index, strongly retains the new table, and fills the row array with `GetAllRows`.

### `StartDisplayingSubtitles`
```cpp
void StartDisplayingSubtitles();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Returns if no rows are available, resets the cue index to zero, then shows the first row immediately unless its `StartTime` is positive and not nearly zero; in that case it schedules display after that many seconds. Subsequent cues are sequenced using each next cue's start time relative to the preceding cue's end time. A nonzero initial delay requires a valid world and timer manager.

### `StopDisplayingSubtitles`
```cpp
void StopDisplayingSubtitles();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Clears both cue timer handles through the current world's timer manager. It does not itself hide the widget or broadcast completion, and it assumes `GetWorld()` is valid when called.

### `SubtitleCueSet`
```cpp
void SubtitleCueSet(const FLimenDialogueCue& InSubtitleCue);
```
* **Specifiers:** Protected `UFUNCTION(BlueprintImplementableEvent)`
* **Parameters:** `InSubtitleCue` — the cue currently being displayed.
* **Returns:** Nothing.
* **Behavior:** Blueprint hook called by `ShowCurrentSubtitle` for a non-null current row. The base class does not update text or colors on its own.

### `ShowWidgetMethod`
```cpp
virtual void ShowWidgetMethod() override;
```
* **Specifiers:** Protected C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets visibility to the state returned by `GetDefaultVisibleState`.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnSubtitleFinish` | `void(ULimenSubtitle* SubtitlePtr)` | Broadcast when the cue path advances beyond the last row, or when `ShowCurrentSubtitle` encounters a null row and logs an error. It does not fire when the row array is empty and `StartDisplayingSubtitles` returns early. |

## Lifecycle & Usage Notes

Set the data table before starting the sequence. The widget retains the table strongly because it stores pointers to its rows, and clears its timers at destruction if the world is still available. Assigning a non-null table replaces the previous row list; assigning `nullptr` leaves the previous data intact. Rows are consumed in the order supplied by `GetAllRows`; timing gaps are calculated as `NextCue->StartTime - CurrentCue->EndTime`, so the input order and nonnegative durations matter. A nearly zero cue duration is hidden immediately. A null current row is logged and terminates the subtitle sequence by broadcasting `OnSubtitleFinish`.

## Related
* [Subtitle Display](limen-subtitles-system-subtitle-display.md)
* [Quick Start: Subtitle Display](limen-subtitles-quickstart-subtitle-display.md)
* [`FSubtitleDelegate`](limen-subtitles-api-fsubtitle-delegate.md)
* [`FLimenDialogueCue`](limen-subtitles-api-flimen-dialogue-cue.md)
* [`ULimenSubtitleDisplay`](limen-subtitles-api-ulimen-subtitle-display.md)