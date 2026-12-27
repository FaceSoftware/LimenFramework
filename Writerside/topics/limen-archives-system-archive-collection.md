# Archive Collection

| |
:--- | :--- |
**Module** | `LimenArchives` |
**Entry Point** | `ULimenArchiveSubsystem` |
**Dependencies** | `LimenStorage`, `LimenSaveSystem`, `LimenWidgets`, `Core`, `CoreUObject`, `Engine`, `UMG` |

## Overview & Problem Solved

Games with journals, letters, or lore entries need to remember which entries the player has found and which have been read. The Archive Collection system does this. You describe each entry as a `ULimenArchive` subclass, register an instance when the player finds it, and the subsystem saves it and restores it in later sessions.

It is a specialization of the LimenStorage [Item Storage](limen-storage-system-item-storage.md) system with the `Dynamic` load policy: entries do not exist until they are collected, and loading creates one object per saved record.

Use it for entries that are collected once and never removed. The module has no public function to remove or reset entries.

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`ULimenArchive`](limen-archives-api-ulimen-archive.md) | Abstract `ULimenStorageItem`. Holds the content of one entry and its read flag. |
[`ULimenArchiveSubsystem`](limen-archives-api-ulimen-archive-subsystem.md) | `ULimenGameInstanceStorageSubsystem`. Owns the collected entries and saves them. |
`FArchiveEvent` | Dynamic multicast delegate type of `OnArchiveAdded`. |
[`ULimenArchiveDisplayWidget`](limen-archives-api-ulimen-archive-display-widget.md) | Base `ULimenWidget` for a reader screen. Holds a reference to one archive. |

### Archive entries

Member | Type | Access from C++ | Meaning |
:--- | :--- | :--- | :--- |
`Paragraphs` | `TArray<FText>` | Protected, `EditAnywhere` | Text in display order. |
`ImageTexture` | `TSoftObjectPtr<UTexture>` | Protected, `EditAnywhere` | Optional image. |
`DisplayWidgetClass` | `TSoftClassPtr<ULimenArchiveDisplayWidget>` | Protected, `EditAnywhere` | Optional widget class for this entry. |
`bHasBeenRead` | `bool` | Private, `SaveGame` | Read flag, `false` on a new object. |
`OnArchiveRead` | `FArchiveDelegate` | Public, C++ only | Broadcast by `SetHasBeenRead()`. |

The entry also inherits `DevelopmentName`, `Category`, and `DisplayName` from `ULimenStorageItem`.

Function | Behavior |
:--- | :--- |
`HasBeenRead()` | Returns the read flag. |
`SetHasBeenRead()` | Sets the flag and broadcasts `OnArchiveRead`. It broadcasts on every call, even if the entry was already read. There is no way to mark an entry unread. |
`GetParagraphs()` | Returns a reference to the paragraph array. |
`GetFullText()` | On the first call, copies the paragraphs, adds an empty entry if there is at least one, joins them with `FText::Join` using two newlines, and caches the `FText`. The result therefore ends with two newlines. No paragraphs gives empty text. Later calls return the cache. |
`GetImage()` | Loads the image synchronously. Returns `nullptr` if unset. |
`GetDisplayWidgetClass()` | Loads the widget class synchronously. Returns `nullptr` if unset. |

All six functions are `BlueprintCallable` in the `Limen|Archives` category.

### The subsystem

The constructor sets two inherited values:

* `SaveDataName = "ArchivesData"`: the collection has its own save slot.
* `StorageType = EStorageType::Dynamic`: loading creates the entries.

The class is concrete, so the engine creates one for each game instance without any project code. Its `ShouldCreateSubsystem` override returns the result of the base implementation and adds no condition.

### Display widget

`ULimenArchiveDisplayWidget` declares one property, `Archive`, which is protected, `BlueprintReadOnly`, and `ExposeOnSpawn`. A Blueprint **Create Widget** node can supply it. The class has no functions, and nothing in this module creates the widget or assigns `Archive`. C++ code outside the class needs a subclass with a public setter.

## Lifecycle & Data Flow

<!-- TODO: verify inherited LimenStorage behavior described on this page (Initialize, Deinitialize, Load, queries, save filtering and subsystem creation); it is implemented outside LimenArchives -->

### 1. Initialization

1. The game instance creates `ULimenArchiveSubsystem`.
2. The inherited `Initialize` gets `ULimenSaveSubsystem` and reads the `ArchivesData` slot.
3. If there is no usable save data, it writes an initial empty save.
4. Otherwise, for each saved record it loads the archive class from the saved class path, creates an object with the subsystem as its outer, applies the saved `SaveGame` values, and adds it through the overridden `AddItem`.

The override of `AddItem` calls the base implementation, casts the item to `ULimenArchive` with `CastChecked` (any other item type asserts), and binds `Save` to the entry's `OnArchiveRead` (removing any earlier binding from this subsystem first). Restored and newly collected entries are therefore wired the same way.

Restoring does not call `AddArchive`, so it does not save and does **not** broadcast `OnArchiveAdded`. Read the collection when your UI opens instead of relying only on the delegate.

### 2. Registration

`AddArchive(NewArchive)`:

1. Returns if `NewArchive` is invalid or that **same object** is already stored.
2. Adds it through `AddItem`, which subscribes to its read event.
3. Calls `Save()`, which writes the whole collection.
4. Broadcasts `OnArchiveAdded(NewArchive)`.

Duplicates are detected by object, not by class. Two instances of the same archive class are both accepted. Check `GetItem(ArchiveClass)` before creating an instance if your game allows only one.

### 3. Queries

The subsystem inherits the C++ queries of `FLimenStorageSubsystem`, for example `GetItem(Class)`, `GetItem<ItemType>()`, `GetItems<ULimenArchive>()`, `GetAllItemsOfCategory<ULimenArchive>(Category)`, `GetCategories()`, and `GetItemCount()`. Class queries include subclasses.

These queries are not exposed to Blueprint. Blueprint graphs can call `AddArchive`, bind `OnArchiveAdded`, and call `HasSavedData`. Listing the collected entries in Blueprint needs a C++ wrapper, such as the function library in the [Quick Start](limen-archives-quickstart-archive-collection.md).

### 4. Reading

1. Your UI gets the stored entry and shows its content.
2. Your code calls `SetHasBeenRead()`. The module never calls it for you.
3. `OnArchiveRead` fires and the subsystem saves the whole collection.

### 5. Teardown

The inherited `Deinitialize` saves the collection once more and releases the entries.

## Decoupling & Extension Points

* **Content:** derive from `ULimenArchive` in C++ or Blueprint. Set the content, name, and category in class defaults.
* **Presentation:** derive from `ULimenArchiveDisplayWidget` and assign it to `DisplayWidgetClass`. Each entry can use a different widget, loaded only when requested.
* **Collection events:** bind `OnArchiveAdded` (C++ or Blueprint).
* **Read events:** bind `OnArchiveRead` on an entry (C++ only). There is no subsystem-wide "read" delegate.
* **Persistence filtering:** override `ShouldSaveData()` on an archive class to leave it out of saves.
* **Subsystem subclassing:** `AddItem` is `protected virtual`, but a derived subsystem is created **in addition to** `ULimenArchiveSubsystem`, because the base class does not suppress itself. Both would use the `ArchivesData` slot unless the subclass changes `SaveDataName`, and `ALimenArchiveItem` would keep using the base class. Prefer a separate class that observes the base subsystem.

## Limitations & Edge Cases

* **Read state needs a registered entry.** `SetHasBeenRead()` on an object that was never added is not saved. A new instance of a collected class also reports unread, so query the stored instance.
* **Only `SaveGame` data is restored.** The entry is rebuilt from its class. Content, name, or category assigned to an instance at runtime is lost, unless your subclass marks it `SaveGame`. The content properties of this class and the storage metadata are not marked.
* **Renamed or removed classes.** A record whose class cannot be loaded is skipped, and the next save no longer contains it. Add class redirectors when renaming archive classes.
* **One shared slot.** The slot name is fixed. It is not separated by game save slot or local player, so starting a new game does not clear the collection.
* **Unreadable slot.** As inherited from LimenStorage, a slot that cannot be read as storage data is replaced by an empty save.
* **Do not call `Load()` again.** Dynamic loading appends to the existing entries and creates duplicates.
* **Full save on every change.** Each new entry and each `SetHasBeenRead()` call rewrites the collection.
* **Cached paragraph list.** `GetFullText()` builds its result once and never invalidates it. Paragraphs added, removed, or replaced after the first call are not reflected. Build the text from `GetParagraphs()` if the array can change at runtime.
<!-- TODO: verify that the cached FText::Join result refreshes after a culture change; this is engine behavior -->
* **Synchronous loading.** `GetImage()`, `GetDisplayWidgetClass()`, and restoring archive classes can block the game thread.
* **No replication.** Each game instance has its own collection. Use it from the game thread.

## Related

* [Quick Start: Archive Collection](limen-archives-quickstart-archive-collection.md)
* [Archive Pickup](limen-archives-system-archive-pickup.md)
* [Module Overview](limen-archives-overview.md)
