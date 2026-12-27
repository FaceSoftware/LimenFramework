# Item Storage

| |
:--- | :--- |
**Module** | `LimenStorage` |
**Entry Point** | Your subclass of `ULimenGameInstanceStorageSubsystem` or `ULimenLocalPlayerStorageSubsystem` |
**Dependencies** | `Core`, `CoreUObject`, `Engine`, `LimenSaveSystem` (public); `ApplicationCore`, `LimenCore`, `Slate`, `SlateCore` (private) |

## Overview & Problem Solved

Settings, collectibles, and similar data share the same needs: a set of objects that outlives levels, can be browsed by type and category, and is written to disk and restored later. The Item Storage system provides that once. You describe each entry as a `ULimenStorageItem` subclass and derive a subsystem that decides which items exist.

The system has two load policies, selected by `StorageType`:

Policy | Who creates the items | What loading does | Typical use |
:--- | :--- | :--- | :--- |
`Static` (default) | Your code, **before** storage is initialized. | Copies saved data into the existing items. | Video, audio, and other settings. |
`Dynamic` | Your code at runtime, as entries are earned. | Replaces the saveable items with new ones built from the saved records. | Collectibles the player discovers. |

Use it when the data is a set of distinct objects. It is not a general-purpose save slot manager: each storage instance writes to one slot.

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`ULimenStorageItem`](limen-storage-api-ulimen-storage-item.md) | Abstract `UObject` that implements `ILimenSaveObjectInterface`. The unit of storage. |
[`FLimenStorageSubsystem`](limen-storage-api-flimen-storage-subsystem.md) | Plain C++ class (not a `UObject`). Owns the items, answers queries, saves and loads. |
[`EStorageType`](limen-storage-api-e-storage-type.md) | Nested `enum class` that selects the load policy. |
[`ULimenGameInstanceStorageSubsystem`](limen-storage-api-ulimen-game-instance-storage-subsystem.md) | `UGameInstanceSubsystem` and `FLimenStorageSubsystem`. One storage per game instance. |
[`ULimenLocalPlayerStorageSubsystem`](limen-storage-api-ulimen-local-player-storage-subsystem.md) | `ULocalPlayerSubsystem` and `FLimenStorageSubsystem`. One storage object per local player. |
[`ULimenStorageSaveData`](limen-storage-api-ulimen-storage-save-data.md) | Empty subclass of `ULimenSaveData`. The object written to the slot. |
`ULimenSaveSubsystem` | External (`LimenSaveSystem`). Reads and writes the slot. |
`FObjectSaveData` | External (`LimenSaveSystem`). The serialized record of one item, including its class path and identifier. |

The storage logic lives in the plain C++ class so that both adapters share it. The adapters connect `Initialize` and `Deinitialize` to `InitializeStorage` and `DeinitializeStorage`, and expose `HasSavedData()` to Blueprint. The local-player adapter also chooses a per-player default slot name.

### Storage items

Member | Type | Specifiers | Meaning |
:--- | :--- | :--- | :--- |
`DevelopmentName` | `FName` | `EditAnywhere` | Internal identifier. `GetUniqueDeterministicId()` returns it. |
`Category` | `FText` | `EditAnywhere` | Grouping used by the category queries. |
`DisplayName` | `FText` | `EditAnywhere` | Player-facing name, used by `GetItemWithDisplayName`. |

`GetDevelopmentName()`, `GetCategory()`, and `GetDisplayName()` are `BlueprintCallable`, listed under the `Limen|Archives` Blueprint category. The three properties themselves are not exposed to Blueprint graphs, and none of them is marked `SaveGame`.

Default implementations of the save interface:

Method | Default |
:--- | :--- |
`ShouldSaveData()` | `true` |
`ShouldLoadData()` | `true` |
`PreDataSaved()`, `PostDataSaved()`, `PreDataLoaded()`, `PostDataLoaded()` | Empty |
`GetUniqueDeterministicId()` | `DevelopmentName` |

The storage code calls `ShouldSaveData()`. For `Static` storage it also calls `ShouldLoadData()`, and `GetUniqueDeterministicId()` when several items share a class. It does not call the four hooks itself.

<!-- TODO: verify whether FObjectSaveData or ULimenSaveData calls the Pre/Post hooks -->
<!-- TODO: verify which properties FObjectSaveData serializes; the module's test item marks its persisted value UPROPERTY(SaveGame) -->

### Ownership

* Each item is held through a `TStrongObjectPtr`, so it is not garbage collected while it is in the storage.
* The current save-data object and the context object are also held strongly. The adapters pass themselves as the context, and that self-reference is released by `DeinitializeStorage()`.
* The save subsystem is held weakly.
* `AddItem` and `RemoveItem` are `protected virtual`. Only the storage subclass changes the collection, so expose your own public function if other code must add items.
* `AddItem` ignores invalid pointers and does not add the same object twice. Different objects of one class are all accepted.

## Lifecycle & Data Flow

### 1. Initialization

The adapters call `InitializeStorage` from `Initialize`:

* **Game instance:** calls `UGameInstanceSubsystem::Initialize`, obtains `ULimenSaveSubsystem` with `Collection.InitializeDependency`, and passes itself as the context.
* **Local player:** calls `ULocalPlayerSubsystem::Initialize`, reaches the game instance through the local player, and gets `ULimenSaveSubsystem` from it. A missing game instance or save subsystem fails a `check`. If `SaveDataName` is empty, it builds a per-player name, then passes itself as the context.

#### Default slot names

The base name is `LimenStorage` followed by the context's class path, with `/`, `.`, and `:` replaced by `_`. A native class `UMyOptionsStorage` in module `MyGame` gives `LimenStorage_Script_MyGame_MyOptionsStorage`.

The local-player adapter appends a suffix to tell players apart:

Local player | Suffix |
:--- | :--- |
Has the primary platform user | None |
Has another valid platform user | `_User<internal id>` |
Has no valid platform user, player index above 0 | `_Player<index>` |
Has no valid platform user, index 0 or not in the game instance's list | None |

The name is chosen once, during `Initialize`. A `SaveDataName` that you set yourself is used unchanged, so a constant value is shared by all local players.

#### `InitializeStorage(InSaveSubsystem, InContextObject)`

1. Stores the context object, drops any earlier save subsystem and save data, and clears the saved-data flag. It does **not** clear the items.
2. If `SaveDataName` is empty and the context is valid, builds the default base name.
3. If the name is still empty, or the save subsystem is invalid, logs a warning to `LogLimenStorage` and returns.
4. Reads the slot with `ULimenSaveSubsystem::LoadData` and casts the result to `ULimenStorageSaveData`.
5. If the cast gives a valid object, sets the saved-data flag and loads the records into the storage.
6. Otherwise, checks whether the slot exists under user index 0:
    * **It exists:** logs an error, releases the save subsystem, and returns. Persistence is disabled for this initialization, so neither `Save()` nor teardown can overwrite the slot.
    * **It does not exist:** writes an initial save of the current items.

The saved-data flag records whether step 4 found storage data. It stays `false` after the initial save and is not updated by later calls to `Save()`. It is also `false` for a slot that exists but cannot be used.

<warning>

A slot that is corrupt or holds another save class stays unusable until you delete it or choose another <code>SaveDataName</code>. The game keeps running with the in-memory items, and only the <code>LogLimenStorage</code> error reports the problem.

</warning>

### 2. Runtime Execution

#### Saving

`Save()` runs the following steps:

1. Creates a new `ULimenStorageSaveData`, replacing the previous one.
2. Adds a record for every valid item whose `ShouldSaveData()` returns `true`, in insertion order.
3. If the save subsystem is still valid, calls `SaveData` with `SaveDataName`. An empty name or a failed write logs `Failed to persist storage to slot '...'; in-memory data is retained.`

`Save()` returns `void`, so callers cannot detect a failed write. Without a save subsystem, only the in-memory snapshot is updated and nothing is logged.

Each save is built from the items currently in the storage. Records from an earlier save that have no matching item now are not carried forward.

Adding or removing an item does not save. Data reaches disk only through `Save()`, the initial save, and teardown.

#### Loading

`Load()` applies the **in-memory** save data. It does not read the slot again. After a `Save()`, it therefore restores the items to that snapshot. Without save data it does nothing.

In `Dynamic` storage, loading first removes every item whose `ShouldSaveData()` returns `true`. That includes items added since the snapshot. Items that are never saved are kept. Removal goes through `RemoveItem`, so overrides of it run.

Then, for each record, loading:

1. Reads the record with `GetObjectSaveData`, skipping it if that fails.
2. Loads the item class synchronously from the stored class path, skipping the record if the class cannot be loaded as a `ULimenStorageItem`.
3. Passes the class and record to the loader for the value returned by `GetStorageType()`.

**`Static` loader.** It collects the valid items whose class is exactly the recorded class and whose `ShouldLoadData()` is `true`.

* With one candidate, the record is loaded into it. The identifier is not compared, so a renamed `DevelopmentName` does not lose the data.
* With several candidates, the first one whose `GetUniqueDeterministicId()` equals the record's identifier receives it.
* With no matching candidate, the record is ignored.

**`Dynamic` loader.** It rejects classes that are not storage items or are abstract, deprecated, or superseded by a newer version. It creates an item with the context object as its outer (the transient package if there is none), and adds it through `AddItem` only if deserialization succeeds. It does not call `ShouldLoadData()`.

<!-- TODO: verify whether Dynamic loading is meant to ignore ShouldLoadData -->

#### Queries

All queries read the in-memory items. Results keep insertion order unless noted.

Function | Result |
:--- | :--- |
`GetItems(Class)` / `GetItems<ItemType>()` | Every item of the class, including subclasses. A null class gives an empty array. |
`GetItem(Class)` / `GetItem<ItemType>()` / `GetItem<ItemType>(Class)` | The first matching item or `nullptr`. The last form also returns `nullptr` if that item is not an `ItemType`. |
`GetItemWithDisplayName(Class, Name)` | The first item of the class whose display name compares equal, or `nullptr`. |
`GetAllItemsOfCategory(Class, Category)` / `GetAllItemsOfCategory<ItemType>(Category)` | Items of the class in that category. |
`GetCategories()` | Distinct categories across all items, in first-seen order. |
`GetCategoriesInAlphabeticalOrder()` | The same list sorted with `ULimenString::CompareText`. |
`GetItemCount()`, `IsStorageEmpty()` | Size of the collection. |
`HasSavedData()` | Whether initialization found existing storage data. |
`GetStorageType()` | The load policy. |

None of these queries, other than `HasSavedData()` on the adapters, is a `UFUNCTION`. Add wrappers in your subclass for Blueprint access.

### 3. Teardown

The adapters call their engine base `Deinitialize()` and then `DeinitializeStorage()`, which:

1. Saves the current items.
2. Empties the collection and releases the save data, context object, and save subsystem reference.
3. Clears the saved-data flag. `SaveDataName` is kept.

A `Save()` after teardown cannot write to disk. The destructor releases references but does not save.

<!-- TODO: verify that ULimenSaveSubsystem can still write while subsystems are being deinitialized -->

## Decoupling & Extension Points

* **Items:** derive from `ULimenStorageItem` in C++ or Blueprint. In C++, override `ShouldSaveData()` to leave an item out of saves, or `ShouldLoadData()` to protect a `Static` item from being overwritten. Read the lone-candidate caveat below before using the latter.
* **Slot name:** set the protected `SaveDataName` in the constructor, or before calling `Super::Initialize`.
* **Policy:** set the protected `StorageType` in the constructor. `GetStorageType()` is also virtual.
* **Collection changes:** override `AddItem` or `RemoveItem`, and call the base implementation, to react to changes. The module has no delegates for this.
* **Persistence:** `InitializeStorage`, `DeinitializeStorage`, `Save`, `Load`, `HasSavedData`, and `GetLoadFunctor` are virtual. `Save_Internal` and `Load_Internal` are private.
* **Loader replacement:** the protected `LoadFunctorMap` holds one `FLoadFunctor` per policy. A subclass can replace an entry, for example to match `Static` records differently.
* **Other hosts:** `FLimenStorageSubsystem` can be used outside the two adapters. The host must call `InitializeStorage` and `DeinitializeStorage` itself.

## Limitations & Edge Cases {id="limitations-edge-cases"}

* **Register `Static` items before initialization.** Items added afterwards are not loaded automatically, and the next save writes their current values over the stored ones.
* **Same-class `Static` items need unique identifiers.** With empty or duplicate `DevelopmentName` values, records can go to the wrong item.
* **A lone `Static` candidate takes every record of its class.** This happens when another item of the class returns `false` from `ShouldLoadData()`, or is no longer registered. Records apply in saved order, so the remaining item can end up with the other item's data.
* **`Dynamic` loading discards unsaved changes.** Saveable items added since the snapshot are dropped, and edits to existing ones are reverted.
* **`Dynamic` loading replaces instances.** Item pointers obtained earlier no longer refer to stored items. Query the storage again.
* **`Dynamic` items registered before initialization are replaced** when a save exists. They survive only on the first run, or if `ShouldSaveData()` returns `false`.
* **Records that cannot be restored are lost at the next save.** This applies to removed or unloadable item classes, failed deserialization, and `Static` records with no matching item.
* **Reinitializing does not save first.** Calling `InitializeStorage` again applies the data on disk over the current items.
* **Default slot follows the class path.** Renaming or moving the subsystem class changes the slot name and the earlier save is no longer found. Set `SaveDataName` explicitly.
* **Per-player suffixes follow platform users.** The default slot depends on the platform user ID, or on the player index when there is none, not on a player account.
* **Item metadata is not marked for saving.** For `Dynamic` items, set `DevelopmentName`, `Category`, and `DisplayName` in class defaults instead of assigning them per instance.
* **Text comparisons are localized.** `GetItemWithDisplayName` and the category queries compare `FText` values. Do not use display names as stable identifiers.
* **No lookup by development name.** Filter the result of `GetItems` yourself.
* **Do not copy a storage object.** The load functors are bound to the instance that constructed them.
* **Threading and networking.** There is no synchronization and no replication. Use the storage from the game thread.

<!-- BUG: Static load gives a lone eligible item all records of its class without checking the identifier -->
<!-- TODO: verify that FObjectSaveData::LoadData (LimenSaveSystem) does not itself reject a mismatched identifier -->

## Related

* [Quick Start: Item Storage](limen-storage-quickstart-item-storage.md)
* [Module Overview](limen-storage-overview.md)
