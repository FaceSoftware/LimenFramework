# LimenStorage

| |
:--- | :--- |
**Plugin** | `LimenCore` (Limen Core 1.0, beta, engine association 5.3) |
**Module** | `LimenStorage` |
**Type** | `Runtime` |
**Loading Phase** | `Default` |

## Overview

`LimenStorage` keeps a collection of `UObject` items for as long as a game instance or a local player lives, lets you query them by class, category, or display name, and persists them to a save slot through `LimenSaveSystem`. It contributes:

* An abstract item base class, `ULimenStorageItem`, carrying a development name, a category, and a display name.
* A plain C++ storage class, `FLimenStorageSubsystem`, that owns the items and handles lookup, saving, and loading.
* Two abstract subsystem adapters, `ULimenGameInstanceStorageSubsystem` and `ULimenLocalPlayerStorageSubsystem`, that bind that storage to an engine lifetime.
* A save-data container, `ULimenStorageSaveData`.

Nothing is created on its own: both subsystem classes are `Abstract`, so your project or another module must derive from one of them. The module declares no delegates, Gameplay Tags, project settings, console commands, or replication.

The module class, `FLimenStorageModule`, has empty `StartupModule()` and `ShutdownModule()` implementations.

## Dependencies

From `LimenStorage.Build.cs`:

Visibility | Modules |
:--- | :--- |
Public | `Core`, `CoreUObject`, `Engine`, `LimenSaveSystem` |
Private | `ApplicationCore`, `Slate`, `SlateCore`, `LimenCore` |

* `LimenSaveSystem` supplies the save subsystem, the save-data base class, the item save interface, and `FObjectSaveData`.
* `ApplicationCore` supplies the platform user lookup used to name local-player save slots.
* `LimenCore` supplies `ULimenString::CompareText` (see [`ULimenString`](limen-core-api-limen-string.md)), used to sort categories.
* The module sources do not use `Slate` or `SlateCore`.

## Systems

System | Purpose | Guides |
:--- | :--- | :--- |
Item Storage | Owns storage items, answers queries, and saves and restores them with a Static or Dynamic policy. | [Architecture](limen-storage-system-item-storage.md), [Quick Start](limen-storage-quickstart-item-storage.md) |

## API Reference

Type | Header | Role |
:--- | :--- | :--- |
[`FLimenStorageModule`](limen-storage-api-flimen-storage-module.md) | `LimenStorage.h` | Module entry point. |
[`ULimenStorageItem`](limen-storage-api-ulimen-storage-item.md) | `LimenStorageItem.h` | Abstract, Blueprintable base class of every stored item. |
[`FLimenStorageSubsystem`](limen-storage-api-flimen-storage-subsystem.md) | `LimenStorageSubsystem.h` | Item collection, queries, and persistence. |
[`EStorageType`](limen-storage-api-e-storage-type.md) | `LimenStorageSubsystem.h` | `Static` or `Dynamic` load policy. |
[`ULimenGameInstanceStorageSubsystem`](limen-storage-api-ulimen-game-instance-storage-subsystem.md) | `LimenStorageSubsystem.h` | Storage with game-instance lifetime. |
[`ULimenLocalPlayerStorageSubsystem`](limen-storage-api-ulimen-local-player-storage-subsystem.md) | `LimenStorageSubsystem.h` | Storage with local-player lifetime. |
[`ULimenStorageSaveData`](limen-storage-api-ulimen-storage-save-data.md) | `LimenStorageSaveData.h` | Save-game object holding one record per saved item. |

## Before You Use It

The [system page](limen-storage-system-item-storage.md) has the details.

* Register `Static` items **before** the storage is initialized.
* Give `Static` items that share a class unique, non-empty `DevelopmentName` values.
* `Dynamic` loading replaces every saveable item with a new instance. Do not keep raw item pointers across `Load()`.
* If the save slot exists but cannot be read as storage data, persistence is disabled and the slot is left untouched.

## Known Issues

* In `Static` storage, when exactly one eligible item of a saved class exists, the loader passes each record of that class to it without checking the record's deterministic ID.

<!-- BUG: Static loading dispatches every record of a class to its sole eligible item without deterministic-ID matching. -->

## Automation Tests

The tests in `Private/Tests` compile only with `WITH_DEV_AUTOMATION_TESTS`. They select the automation flag name by engine version, so they account for versions before and after 5.5.

Test | What it checks |
:--- | :--- |
`Limen.Storage.Registry.DuplicateAndMissing` | Adding, removing, duplicate and null handling, missing-item lookups. |
`Limen.Storage.Lookup.ClassFilters` | Class filtering of display-name and category lookups, category de-duplication. |
`Limen.Storage.Load.EmptyRecord` | Loading before any save, and an empty record, leave the storage unchanged. |
`Limen.Storage.Load.DynamicAndCorruptRecords` | `Dynamic` loading skips a corrupt record and invalid or abstract classes. |
`Limen.Storage.Load.SameClassItems` | `Static` items sharing a class restore their own data in any registration order. |
`Limen.Storage.Load.DynamicRepeatedReload` | Repeated loads and initializations do not duplicate items; non-saveable items are kept. |
`Limen.Storage.Lifecycle.InitialSaveAndReload` | Initial save, reload, a failed write, and teardown. |
`Limen.Storage.Lifecycle.DefaultSlotAndMissingDependency` | Default slot naming and missing save subsystem or context. |
`Limen.Storage.Lifecycle.ForeignSlotPreserved` | A slot holding another save class is not overwritten. |
`Limen.Storage.Lifecycle.LocalPlayerSlots` | Local players get separate default slots; explicit names are kept. |

Most tests drive `FLimenStorageSubsystem` directly. `LocalPlayerSlots` covers slot naming in the local-player adapter. The game-instance adapter is not covered.
