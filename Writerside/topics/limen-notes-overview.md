# LimenNotes

| |
:--- | :--- |
**Plugin** | `LimenInteraction` |
**Module** | `LimenNotes` |
**Type** | `Runtime` |
**Loading Phase** | `Default` |
**Public Dependencies** | `Core`, `LimenInteraction` |
**Private Dependencies** | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `LimenCore`, `LimenSaveSystem` |

## Overview

`LimenNotes` provides a world item that carries readable text. The module has one gameplay type, `ALimenNote`, which derives from `ALimenItemBase` in `LimenInteraction`. It stores an `FText`, returns it from a placed actor or from a note class that has not been spawned, and leaves out the item image scene-capture subobject.

The module does not show the text. It has no widget, delegate, read flag, collection, or save data. Your project reads the text and presents it. If you need collected entries with a read state and persistence, see [LimenArchives](limen-archives-overview.md).

The `LimenInteraction` plugin declares dependencies on the `LimenCore` and `Niagara` plugins.

## Systems

System | Purpose | Guides |
:--- | :--- | :--- |
Note Item | The note actor, its text, and class-default text lookup. | [Architecture](limen-notes-system-note-item.md), [Quick Start](limen-notes-quickstart-note-item.md) |

## Public Types

Type | Header | Role |
:--- | :--- | :--- |
[`ALimenNote`](limen-notes-api-a-limen-note.md) | `Items/LimenNote.h` | Item actor that carries note text. |
[`FLimenNotesModule`](limen-notes-api-f-limen-notes-module.md) | `LimenNotes.h` | Module startup and shutdown. Both functions are empty. |

## Automation Tests

The module's test is compiled when `WITH_DEV_AUTOMATION_TESTS` is set. Run it from the Automation window or with `Automation RunTests Limen.Interaction.Notes`.

Test | Covers |
:--- | :--- |
`Limen.Interaction.Notes.WorldTextAndMissingClass` | Empty text for a null class and for `ALimenNote` itself, class-default lookup, a spawned note beginning play, and a text change on one instance that affects neither another instance nor the class default. |

<!-- TODO: verify the test compiles on the targeted engine version. It uses EAutomationTestFlags_ApplicationContextMask, which may require a newer engine than the 5.3 listed in LimenInteraction.uplugin -->
