# ULimenSubtitleDisplay

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Header** | `#include "UMG/LimenSubtitleDisplay.h"` |
**Inherits** | `ULimenWidget` |
**Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`ULimenSubtitleDisplay` is the abstract container responsible for placing active `ULimenSubtitle` widgets on screen. A project supplies a concrete Widget Blueprint subclass and implements the Blueprint hooks that add and remove individual subtitle widgets from its layout. The dialogue subsystem creates and shows the configured display at world begin play, then calls `AddSubtitle` for a session's subtitle widget.

The display tracks active subtitle widgets and provides a reverse-insertion-order copy for layout logic. It does not itself determine cue text or timing; each subtitle widget runs its own cue timers.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `ActiveSubtitles` | `TArray<ULimenSubtitle*>` | Empty | `UPROPERTY()` | GC-visible collection of subtitle widgets currently managed by this display. It is private and is updated by `AddSubtitle` and the finish lambda. |

## Functions

### `BeginDestroy`
```cpp
virtual void BeginDestroy() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls `RemoveFromParent` for each active subtitle, empties the array, and then calls the base implementation.

### `AddSubtitle`
```cpp
void AddSubtitle(ULimenSubtitle* InSubtitle);
```
* **Specifiers:** C++ only
* **Parameters:** `InSubtitle` — subtitle widget to manage; must not be null (`check`).
* **Returns:** Nothing.
* **Behavior:** Adds a completion lambda that removes the widget from the Blueprint layout, hides it, hides/removes it from its parent, and removes it from `ActiveSubtitles`. It then invokes `AddToScreen`, hides the widget, starts its cue sequence, and appends it to the active array.

### `RemoveSubtitle`
```cpp
void RemoveSubtitle(ULimenSubtitle* InSubtitle);
```
* **Specifiers:** C++ only
* **Parameters:** `InSubtitle` — subtitle widget to stop and remove from the Blueprint layout; `nullptr` is ignored.
* **Returns:** Nothing.
* **Behavior:** Returns for `nullptr`; otherwise stops the subtitle's timers, invokes `RemoveFromScreen`, hides it, hides and removes it from its parent, and removes it from `ActiveSubtitles`.

### `SubtitleDismissed`
```cpp
virtual void SubtitleDismissed(ULimenSubtitle* Subtitle);
```
* **Specifiers:** Protected C++ virtual
* **Parameters:** `Subtitle` — dismissed widget.
* **Returns:** Nothing.
* **Behavior:** Calls the Blueprint `RemoveFromScreen` hook. The current `.cpp` implementation does not call this method elsewhere.

### `AddToScreen`
```cpp
void AddToScreen(ULimenSubtitle* NewSubtitle);
```
* **Specifiers:** `UFUNCTION(BlueprintImplementableEvent)`
* **Parameters:** `NewSubtitle` — widget to place in the display's layout.
* **Returns:** Nothing.
* **Behavior:** Blueprint extension point called by `AddSubtitle`; the base class does not implement layout insertion.

### `RemoveFromScreen`
```cpp
void RemoveFromScreen(ULimenSubtitle* NewSubtitle);
```
* **Specifiers:** `UFUNCTION(BlueprintImplementableEvent)`
* **Parameters:** `NewSubtitle` — widget to remove from the display's layout.
* **Returns:** Nothing.
* **Behavior:** Blueprint extension point called when a subtitle finishes or is explicitly removed.

### `GetSortedSubtitles`
```cpp
TArray<ULimenSubtitle*> GetSortedSubtitles() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** None.
* **Returns:** A copy of `ActiveSubtitles` in reverse insertion order; the stored array is unchanged.
* **Behavior:** Copies the active array and swaps its endpoints inward to reverse the copy.

## Delegates & Events

The display declares no delegates. `AddSubtitle` binds to the subtitle widget's `OnSubtitleFinish` event and performs removal when it fires.

## Lifecycle & Usage Notes

Subclass this abstract widget and implement both Blueprint events to provide the actual layout. Its active array contains GC-visible references; destruction removes those widgets from their parents. `RemoveSubtitle` performs explicit timer cancellation, visual removal, hiding, detachment, and active-array removal; the normal end-of-sequence path performs corresponding cleanup through the finish delegate lambda.

<!-- BUG: AddSubtitle starts the cue sequence before adding the widget to ActiveSubtitles; if all cue completion happens synchronously (for example, a zero-duration final cue), the finish lambda removes nothing and the finished widget is then appended as active. -->

## Related
* [Subtitle Display](limen-subtitles-system-subtitle-display.md)
* [Quick Start: Subtitle Display](limen-subtitles-quickstart-subtitle-display.md)
* [`ULimenSubtitle`](limen-subtitles-api-ulimen-subtitle.md)