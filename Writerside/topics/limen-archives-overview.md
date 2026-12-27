# LimenArchives

| |
:--- | :--- |
**Plugin** | `LimenInteraction` |
**Module** | `LimenArchives` |
**Type** | `Runtime` |
**Loading Phase** | `Default` |
**Public Dependencies** | `Core`, `LimenCore`, `LimenInteraction`, `LimenStorage`, `LimenWidgets`, `LimenSaveSystem` |
**Private Dependencies** | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `UMG` |

## Overview

`LimenArchives` provides readable collectibles such as journals, letters, and lore entries. An archive is a `UObject` that holds text paragraphs, an optional image, an optional display widget class, and a read flag. The player's collected archives are kept for the game instance and written to their own save slot. A world actor lets the player collect an archive by interacting with it.

The module does not contain an archive menu or reader layout. It supplies a base widget class, and your project creates, fills, and shows the widget.

The `LimenInteraction` plugin declares dependencies on the `LimenCore` and `Niagara` plugins.

## Systems

System | Purpose | Guides |
:--- | :--- | :--- |
Archive Collection | Archive entry data, the collected set, read state, persistence, and the display widget base. | [Architecture](limen-archives-system-archive-collection.md), [Quick Start](limen-archives-quickstart-archive-collection.md) |
Archive Pickup | The interactable world actor that registers an archive and removes itself. | [Architecture](limen-archives-system-archive-pickup.md), [Quick Start](limen-archives-quickstart-archive-pickup.md) |

The pickup depends on the collection. The collection works without the pickup: call `ULimenArchiveSubsystem::AddArchive` from any gameplay code. A pickup counts as collected only when the collection holds an entry of exactly its bound class.

## Public Types

Type | Header | System | API Reference |
:--- | :--- | :--- | :--- |
`ULimenArchive` | `Archives/LimenArchive.h` | Archive Collection | [API](limen-archives-api-ulimen-archive.md) |
`ULimenArchive::FArchiveDelegate` | `Archives/LimenArchive.h` | Archive Collection | [Archive API](limen-archives-api-ulimen-archive.md) |
`ULimenArchiveSubsystem` | `Subsystems/LimenArchiveSubsystem.h` | Archive Collection | [API](limen-archives-api-ulimen-archive-subsystem.md) |
`FArchiveEvent` | `Subsystems/LimenArchiveSubsystem.h` | Archive Collection | [Subsystem API](limen-archives-api-ulimen-archive-subsystem.md) |
`ULimenArchiveDisplayWidget` | `UMG/LimenArchiveDisplayWidget.h` | Archive Collection | [API](limen-archives-api-ulimen-archive-display-widget.md) |
`ALimenArchiveItem` | `Items/LimenArchiveItem.h` | Archive Pickup | [API](limen-archives-api-alimen-archive-item.md) |
`FLimenArchivesModule` | `LimenArchives.h` | Module startup and shutdown. Both functions are empty. | [API](limen-archives-api-flimen-archives-module.md) |

## Automation Tests

The module's tests are compiled when `WITH_DEV_AUTOMATION_TESTS` is set. Run them from the Automation window or with `Automation RunTests Limen.Interaction.Archives`.

Test | Covers |
:--- | :--- |
`Limen.Interaction.Archives.RegistrationAndReadSave` | Registration, duplicate rejection by instance, notification, and saving on read. |
`Limen.Interaction.Archives.DynamicPersistenceAndText` | Restoring from save data, the persisted read flag, and combined text. |
`Limen.Interaction.Archives.WorldMissingValues` | Pickup behavior without an archive class or archive subsystem. |
