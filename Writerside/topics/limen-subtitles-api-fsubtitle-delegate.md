# FSubtitleDelegate

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Header** | `#include "UMG/LimenSubtitle.h"` |
**Inherits** | Native multicast delegate |
**Reflection** | `DECLARE_MULTICAST_DELEGATE_OneParam` |

## Purpose & Role

`FSubtitleDelegate` is the native completion-event type exposed by `ULimenSubtitle::OnSubtitleFinish`. Its single argument identifies the widget whose cue sequence ended. The subtitle display uses this event to remove the widget from its layout and active list.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| — | — | — | — | The delegate type declares no properties. |

## Functions

This delegate type declares no functions of its own. Subscribe to the `OnSubtitleFinish` member on a subtitle widget.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `FSubtitleDelegate` | `void(ULimenSubtitle* SubtitlePtr)` | The subtitle widget broadcasts after advancing beyond its final row, or when a null current row is encountered. An empty row array does not produce a broadcast. |

## Lifecycle & Usage Notes

This is a native multicast delegate, not a Blueprint-reflected event. `ULimenSubtitleDisplay::AddSubtitle` binds a lambda to it when the widget is added; the lambda performs the normal hide/detach and active-list removal work.

## Related
* [Subtitle Display](limen-subtitles-system-subtitle-display.md)
* [Quick Start: Subtitle Display](limen-subtitles-quickstart-subtitle-display.md)
* [`ULimenSubtitle`](limen-subtitles-api-ulimen-subtitle.md)