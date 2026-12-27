# LimenSubtitles

| |
:--- | :--- |
**Plugin** | `LimenCore` |
**Module** | `LimenSubtitles` |
**Type** | `Runtime` |
**Loading Phase** | `Default` |
**Public Dependencies** | `Core`, `Engine`, `DeveloperSettings`, `LimenCore`, `LimenWidgets` |
**Private Dependencies** | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `UMG`, `LimenThreadPool` |

## Overview

`LimenSubtitles` plays dialogue that is described by a `UDataTable` of timed cues, and shows the matching subtitles on screen. It provides:

- A world subsystem that starts, stops, and reports on dialogue sessions.
- An abstract dialogue player that your game subclasses to produce audio (or anything else) for a session.
- A registry that maps speaker identifiers to the components that emit their voice.
- Two abstract widgets that run the cue timing and lay subtitles out on screen.

The module does not play audio itself and ships no concrete dialogue player or widgets. Before anything is heard or seen, your project must supply:

1. A C++ subclass of `UDialoguePlayerBase`.
2. A Widget Blueprint derived from `ULimenSubtitle`.
3. A Widget Blueprint derived from `ULimenSubtitleDisplay`.

The module class, `FLimenSubtitlesModule`, has empty `StartupModule()` and `ShutdownModule()` implementations. The module declares no Gameplay Tags, log categories, or console commands.

## Choosing a System

Need | System |
:--- | :--- |
Start, stop, and observe a dialogue session, or plug in your own audio playback | [Dialogue Playback](limen-subtitles-system-dialogue-playback.md) |
Find the component in the world that should emit a given speaker's voice | [Speaker Registry](limen-subtitles-system-speaker-registry.md) |
Build the on-screen subtitle widgets, or show timed subtitles without a dialogue session | [Subtitle Display](limen-subtitles-system-subtitle-display.md) |

## Systems

- [Dialogue Playback](limen-subtitles-system-dialogue-playback.md) — `ULimenDialogueSubsystem`, `UDialoguePlayerBase`
- [Speaker Registry](limen-subtitles-system-speaker-registry.md) — `ULimenDialogueSpeakerComponent`
- [Subtitle Display](limen-subtitles-system-subtitle-display.md) — `ULimenSubtitleDisplay`, `ULimenSubtitle`

## Quick Start

- [Dialogue Playback](limen-subtitles-quickstart-dialogue-playback.md)
- [Speaker Registry](limen-subtitles-quickstart-speaker-registry.md)
- [Subtitle Display](limen-subtitles-quickstart-subtitle-display.md)

## API Reference

Type | Kind | Header |
:--- | :--- | :--- |
[ULimenDialogueSubsystem](limen-subtitles-api-ulimen-dialogue-subsystem.md) | World subsystem | `Subsystems/LimenDialogueSubsystem.h` |
[FDialogueEventData](limen-subtitles-api-fdialogue-event-data.md) | Dynamic multicast delegate | `Subsystems/LimenDialogueSubsystem.h` |
[FDialogueEndEvent](limen-subtitles-api-fdialogue-end-event.md) | Dynamic delegate | `Subsystems/LimenDialogueSubsystem.h` |
[UDialoguePlayerBase](limen-subtitles-api-udialogue-player-base.md) | Abstract `UObject` | `DialoguePlayer/DialoguePlayerBase.h` |
[FDialogueEvent](limen-subtitles-api-fdialogue-event.md) | Native multicast delegate | `DialoguePlayer/DialoguePlayerBase.h` |
[ULimenDialogueSpeakerComponent](limen-subtitles-api-ulimen-dialogue-speaker-component.md) | Actor component | `Components/LimenDialogueSpeakerComponent.h` |
[ULimenSubtitleDisplay](limen-subtitles-api-ulimen-subtitle-display.md) | Abstract widget | `UMG/LimenSubtitleDisplay.h` |
[ULimenSubtitle](limen-subtitles-api-ulimen-subtitle.md) | Abstract widget | `UMG/LimenSubtitle.h` |
[FSubtitleDelegate](limen-subtitles-api-fsubtitle-delegate.md) | Native multicast delegate | `UMG/LimenSubtitle.h` |
[FLimenDialogueCue](limen-subtitles-api-flimen-dialogue-cue.md) | Data table row struct | `Structs/SubtitleCoreStructs.h` |
[ULimenSubtitlesDeveloperSettings](limen-subtitles-api-ulimen-subtitles-developer-settings.md) | Developer settings | `Developer/LimenSubtitlesDeveloperSettings.h` |
[FLimenSubtitlesModule](limen-subtitles-api-flimen-subtitles-module.md) | Module interface | `LimenSubtitles.h` |

## Project Settings

The settings appear under **Project Settings > Game > Limen Subtitles**. The class is declared with `Config=Limen`.

Property | Type | Default | Effect |
:--- | :--- | :--- | :--- |
`SubtitlesDelay` | `float` | `0` | Seconds between a play request and the subtitle widget being added to the display. |
`DialogueDelay` | `float` | `0` | Seconds between a play request and `UDialoguePlayerBase::PlayDialogue`. |
`SubtitleDisplayWidgetClass` | `TSubclassOf<ULimenSubtitleDisplay>` | None | Container widget created when world play begins. |
`SubtitleWidgetClass` | `TSubclassOf<ULimenSubtitle>` | None | Widget created for each dialogue session. |
`DialoguePlayerClass` | `TSubclassOf<UDialoguePlayerBase>` | None | Player created for each dialogue session. Required. |

The subsystem copies these values once, when it initializes for a world.

The equivalent entries in `Config/DefaultLimen.ini` are:

```ini
[/Script/LimenSubtitles.LimenSubtitlesDeveloperSettings]
SubtitlesDelay=0.0
DialogueDelay=0.0
DialoguePlayerClass=/Script/MyGame.MyDialoguePlayer
SubtitleDisplayWidgetClass=/Game/UI/WBP_SubtitleDisplay.WBP_SubtitleDisplay_C
SubtitleWidgetClass=/Game/UI/WBP_Subtitle.WBP_Subtitle_C
```

<!-- TODO: verify that edits made in Project Settings are written to Config/DefaultLimen.ini. The class declares Config=Limen without DefaultConfig. -->

## Consuming the Module

```csharp
PublicDependencyModuleNames.AddRange(new string[]
{
    "Core", "CoreUObject", "Engine",
    "LimenSubtitles", "LimenThreadPool",

    // Only needed if you include the widget or developer settings headers.
    "LimenWidgets", "UMG"
});
```

<warning>
<p>The widget headers in this module declare UMG types, but <code>LimenSubtitles.Build.cs</code> lists <code>UMG</code> as a private dependency. Declare it in your own module if you include those headers.</p>
</warning>

`LimenDialogueSubsystem.h` also includes `Utils/TAtomicArray.h`. No source file in this module shows which dependency provides it. The documentation tree lists `TAtomicArray` under `LimenCore`, which is a public dependency. The example above and the Quick Start pages still list `LimenThreadPool` as a precaution.

<!-- TODO: verify which module provides Utils/TAtomicArray.h. If it is LimenCore, remove LimenThreadPool from the consumer examples. If it is LimenThreadPool, it should be a public dependency of LimenSubtitles. -->

## Automation Tests

`Private/Tests/LimenSubtitleRuntimeTests.cpp` is compiled when `WITH_DEV_AUTOMATION_TESTS` is set.

Test | Covers |
:--- | :--- |
`Limen.Core.Subtitles.PlayerFinishAndStopEvents` | The player's finish event fires once per session, and not while idle. |
`Limen.Core.Subtitles.DelayedPlaybackStopAndTeardown` | Delayed start, cancellation before start, and subsystem teardown without callbacks. |
`Limen.Core.Subtitles.ConcurrentCompletionCallbacks` | Per-session callbacks for one table played twice, and synchronous completion. |
`Limen.Core.Subtitles.MissingDataAndPlayerClass` | Null table, wrong row struct, and missing player class. |
`Limen.Core.Subtitles.SpeakerRegistrationLifecycle` | Registration on `BeginPlay`, duplicate and null rejection, and unregistration. |

Run them from the editor's automation window by filtering on `Limen.Core.Subtitles`. None of them create the subtitle widgets, so cue timing and layout are not covered.
