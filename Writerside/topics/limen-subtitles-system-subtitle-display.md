# Subtitle Display

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Entry Point** | `ULimenSubtitleDisplay` |
**Dependencies** | `Engine`, `UMG`, `LimenCore`, `LimenWidgets` |

## Overview & Problem Solved

This system turns a dialogue table into text that appears and disappears on time. It separates **timing**, which is done in C++, from **appearance and layout**, which are done in Widget Blueprints.

It is used automatically by [Dialogue Playback](limen-subtitles-system-dialogue-playback.md). You can also create the widgets yourself when you want timed text without a dialogue session.

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`ULimenSubtitleDisplay`](limen-subtitles-api-ulimen-subtitle-display.md) | Abstract container. Keeps the list of active subtitle widgets and asks Blueprint to add or remove them. |
[`ULimenSubtitle`](limen-subtitles-api-ulimen-subtitle.md) | Abstract widget for one dialogue table. Runs the cue timers and asks Blueprint to present each cue. |
[`FSubtitleDelegate`](limen-subtitles-api-fsubtitle-delegate.md) | Type of `ULimenSubtitle::OnSubtitleFinish`. |
[`FLimenDialogueCue`](limen-subtitles-api-flimen-dialogue-cue.md) | The data for one cue. |

Both widgets derive from `ULimenWidget` in the `LimenWidgets` module.

### Blueprint events

Widget | Event or function | Kind | Your responsibility |
:--- | :--- | :--- | :--- |
`ULimenSubtitleDisplay` | `AddToScreen(NewSubtitle)` | Blueprint implementable event | Parent the widget into your layout. |
`ULimenSubtitleDisplay` | `RemoveFromScreen(NewSubtitle)` | Blueprint implementable event | Remove it. This can be called more than once for the same widget, and for a widget that was never added. |
`ULimenSubtitleDisplay` | `GetSortedSubtitles()` | Blueprint callable | Read the active widgets, newest first. |
`ULimenSubtitle` | `SubtitleCueSet(InSubtitleCue)` | Blueprint implementable event | Write the speaker name, text, and colors into your controls. |

If `AddToScreen` is not implemented, the subtitle widget is never parented and nothing appears. These events cannot be overridden in C++.

## Lifecycle & Data Flow

### 1. Initialization

When world play begins, the dialogue subsystem creates the configured display widget and calls `ShowWidget()`.

<!-- TODO: verify in LimenWidgets that ULimenWidget::ShowWidget adds the display to the viewport. LimenSubtitles does not call AddToViewport itself. -->

For each session, if `SubtitleWidgetClass` is set, the subsystem creates a subtitle widget and calls `SetSubtitleData(Table)`. That cancels any pending cue timers, keeps a strong reference to the table, and collects pointers to all of its rows, in table order. A null table is ignored and leaves the previous data in place.

The `ULimenSubtitle` constructor calls `SetWidgetLevel(21)`, and `NativeConstruct` hides the widget.

<!-- TODO: verify in LimenWidgets what widget level 21 controls. -->

### 2. Adding a subtitle

`AddSubtitle(Widget)`:

1. Binds a handler to the widget's `OnSubtitleFinish`.
2. Calls `AddToScreen`.
3. Hides the widget.
4. Adds the widget to the active list.
5. Calls `StartDisplayingSubtitles()`.

The widget is listed before its sequence starts, so a sequence that finishes inside `StartDisplayingSubtitles()` is still removed correctly.

### 3. Cue timing

`StartDisplayingSubtitles()` does nothing for an empty table. Otherwise it starts at the first row, after `StartTime` seconds if that value is positive, and immediately if it is zero, nearly zero, or negative.

For each cue:

1. The widget is shown, then `SubtitleCueSet` is called.
2. After `EndTime - StartTime` seconds, the widget is hidden. A cue with a zero, nearly zero, or negative duration is hidden at once.
3. If there is no next row, `OnSubtitleFinish` is broadcast.
4. Otherwise the next cue is shown after `Next.StartTime - Current.EndTime` seconds, or at once if that gap is zero, nearly zero, or negative.

If a row pointer is null when its turn comes, `LogLimen` receives the error `Unable to get subtitle data table row with name "<RowName>"`, `OnSubtitleFinish` is broadcast, and the sequence ends.

Showing a widget sets its visibility to the default visible state configured through `ULimenWidget`.

Rows are **not** sorted by time. Each delay is calculated from the previous row, so the order of the rows in the table is the playback order.

### 4. Completion and removal

When the sequence ends on its own, the display calls `RemoveFromScreen`, hides the widget, calls `HideAndRemoveFromParent()`, and removes it from the active list.

When a session finishes or is stopped, the subsystem calls `RemoveSubtitle(Widget)`. That cancels the cue timers and then performs the same four removal steps. A null widget is ignored.

### 5. Teardown

`ULimenSubtitle::BeginDestroy` clears its timers. `ULimenSubtitleDisplay::BeginDestroy` removes the remaining active widgets from their parents and empties the list. When the dialogue subsystem deinitializes, it removes the display from its parent. It does not call `RemoveSubtitle` for the sessions that are still active.

## Decoupling & Extension Points

- The three Blueprint events above are the intended customization points.
- `ULimenSubtitle::OnSubtitleFinish` is a public native delegate that fires when the last cue ends on its own. It does not fire when the sequence is stopped.
- `ULimenSubtitle::ShowWidgetMethod()` is overridden to apply the default visible state and can be overridden again.
- `ULimenSubtitleDisplay::SubtitleDismissed(Subtitle)` is a protected virtual that calls `RemoveFromScreen`. Nothing in the module calls it, so overriding it has no effect on the built-in flow.

## Limitations & Edge Cases

- **Overlapping cues do not overlap on screen.** One widget shows one cue at a time. A row that starts before the previous row ends is shown when the previous one ends, keeps its full duration, and so pushes every later cue back.
- **Invalid times are skipped over.** A cue whose `EndTime` is not greater than its `StartTime` is shown and hidden in the same call, so it is never visible.
- **Timing is chained.** Each delay is a separate one-shot timer that starts when the previous one fires, so small frame-sized offsets can add up over a long table.
- **Active does not mean visible.** `GetSortedSubtitles()` includes widgets that are waiting for their first cue or are between two cues.
- **The finish handler captures the display.** `AddSubtitle` binds a lambda that holds a raw pointer to the display and never unbinds it. Do not keep a subtitle widget running after its display is destroyed; call `RemoveSubtitle` first.
- **Do not edit a table while it is playing.** The widget holds raw pointers to the row memory.
- **World required.** `StartDisplayingSubtitles()` and `StopDisplayingSubtitles()` use `GetWorld()` without a null check.
- Each widget added with `AddSubtitle` should be a new instance. Adding the same widget again binds the finish handler a second time.

## Related

* [Quick Start: Subtitle Display](limen-subtitles-quickstart-subtitle-display.md)
* [Dialogue Playback](limen-subtitles-system-dialogue-playback.md)
* [Module Overview](limen-subtitles-overview.md)
