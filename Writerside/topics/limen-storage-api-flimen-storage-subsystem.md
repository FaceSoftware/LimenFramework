# FLimenStorageSubsystem

| |
:--- | :--- |
**Module** | `LimenStorage` |
**Header** | `#include "LimenStorageSubsystem.h"` |
**Inherits** | None (plain C++ class) |
**Reflection** | Plain C++ |

## Purpose & Role

`FLimenStorageSubsystem` owns a collection of `ULimenStorageItem` objects and provides class-, category-, and display-name-based queries. It coordinates saving and restoring item records through `ULimenSaveSubsystem`, while `ULimenGameInstanceStorageSubsystem` and `ULimenLocalPlayerStorageSubsystem` provide Unreal subsystem lifetimes around it.

It is a regular C++ object, not an Unreal subsystem or UObject. A concrete adapter initializes it with the save subsystem and a context UObject, then deinitializes it during teardown. The load strategy is selected by [`EStorageType`](limen-storage-api-e-storage-type.md); the base constructor chooses `Static`.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `StorageType` | `EStorageType` | `EStorageType::Static` | Protected C++ member | Chooses the callback used to restore save records. There is no public setter; derived storage implementations can configure it. |
| `SaveDataName` | `FString` | Empty | Protected C++ member | Slot name used with the save subsystem. If empty during initialization and the context is valid, it is generated from the context class path with `/`, `.`, and `:` replaced by `_`. A subclass can set a stable explicit name before initialization. |
| `LoadFunctorMap` | `TMap<EStorageType, FLoadFunctor>` | Populated by the constructor for `Static` and `Dynamic` | Protected C++ member | Maps each built-in policy to its item restoration callback. `GetLoadFunctor()` asserts if the selected key is absent. |

`FLoadFunctor` is the public alias `TFunction<void(const UClass*, FObjectSaveData&)>`; each callback receives the resolved item class and one serialized object record.

## Functions

### `FLimenStorageSubsystem`
```cpp
FLimenStorageSubsystem();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** A new storage object.
* **Behavior:** Sets the policy to `Static`, clears the saved-data state, and installs the `Static` and `Dynamic` load callbacks. Static loading gathers valid stored items whose runtime class exactly matches the record class and whose `ShouldLoadData()` returns true; with one candidate it passes the record to that item without checking its deterministic ID, while multiple candidates are matched by deterministic ID. Dynamic loading rejects invalid, abstract, deprecated, or superseded item classes, constructs an item using the context as outer (or the transient package if the context is no longer valid), and adds it only when the record loads successfully.

### `~FLimenStorageSubsystem`
```cpp
virtual ~FLimenStorageSubsystem();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Clears the item collection and releases the current save-data and context references.

### `InitializeStorage`
```cpp
virtual void InitializeStorage(ULimenSaveSubsystem* InSaveSubsystem, UObject* InContextObject);
```
* **Specifiers:** C++ only; virtual.
* **Parameters:**
  * `InSaveSubsystem` — Save subsystem used to load and save this storage. It must be valid to perform persistence.
  * `InContextObject` — Context retained strongly and used as the outer for dynamically-created items. If no slot name is configured, a valid context class path is used to derive one.
* **Returns:** Nothing.
* **Behavior:** Retains the context; clears previous save-subsystem/save-data references and resets `bHasSavedData`. It derives a slot name when possible, then warns and returns if the slot is still empty or the save subsystem is invalid. Otherwise it loads the slot and casts the result to `ULimenStorageSaveData`. A valid container sets `bHasSavedData` and is loaded. If no valid container is returned and the slot does not exist, it writes an initial save; if a slot already exists but cannot be loaded as storage data, it logs an error, disables persistence for this instance, and leaves that slot untouched. The initial save does not set `bHasSavedData` to true.

### `DeinitializeStorage`
```cpp
virtual void DeinitializeStorage();
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Runs a save pass, clears all items, releases the current save data, context, and weak save-subsystem reference, then resets `bHasSavedData`.

### `GetCategories`
```cpp
virtual TArray<FText> GetCategories() const;
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** None.
* **Returns:** Distinct category texts from the currently valid storage items.
* **Behavior:** Traverses typed item results and de-duplicates categories using `FText::CompareTo`. The returned order is the order in which categories are first encountered; it is not sorted.

### `GetCategoriesInAlphabeticalOrder`
```cpp
virtual TArray<FText> GetCategoriesInAlphabeticalOrder() const;
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** None.
* **Returns:** The distinct categories sorted using `ULimenString::CompareText`.
* **Behavior:** Calls `GetCategories()` and sorts its result.

### `GetItemCount`
```cpp
virtual int32 GetItemCount() const;
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** None.
* **Returns:** `StorageItems.Num()`.
* **Behavior:** Reports the collection's raw number of entries; unlike query methods, it does not filter entries through `IsValid`.

### `IsStorageEmpty`
```cpp
virtual bool IsStorageEmpty() const;
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** None.
* **Returns:** Whether the backing item array is empty.
* **Behavior:** Checks `StorageItems.IsEmpty()` without performing a validity-filtered query.

### `GetItemWithDisplayName`
```cpp
virtual ULimenStorageItem* GetItemWithDisplayName(TSubclassOf<ULimenStorageItem> ItemClass, const FText& InDisplayName) const;
```
* **Specifiers:** C++ only; virtual.
* **Parameters:**
  * `ItemClass` — Class filter; matching uses `IsA`, so subclasses are included. An unset class yields no candidates.
  * `InDisplayName` — Text compared with each candidate's display name using `FText::CompareTo`.
* **Returns:** The first matching item, or `nullptr` if none matches.
* **Behavior:** Gets class-filtered items and returns the first whose display name compares equal to the requested text.

### `GetAllItemsOfCategory` (class-filtered)
```cpp
virtual TArray<ULimenStorageItem*> GetAllItemsOfCategory(TSubclassOf<ULimenStorageItem> ItemClass, const FText& InCategory) const;
```
* **Specifiers:** C++ only; virtual.
* **Parameters:**
  * `ItemClass` — Class filter applied with `IsA`; an unset class produces an empty result.
  * `InCategory` — Category text compared with `FText::CompareTo`.
* **Returns:** All valid matching items in storage iteration order.
* **Behavior:** Filters the class-query result by category equality.

### `GetAllItemsOfCategory` (typed template)
```cpp
template<typename ItemType = ULimenStorageItem>
TArray<ItemType*> GetAllItemsOfCategory(const FText& InCategory) const;
```
* **Specifiers:** C++ template; `ItemType` must derive from `ULimenStorageItem` (`static_assert`).
* **Parameters:** `InCategory` — Category text compared with `FText::CompareTo`.
* **Returns:** Matching objects cast to `ItemType*`.
* **Behavior:** Iterates `GetItems<ItemType>()`, compares each category, and appends matching items. The template implementation is inline in the public header.

### `Save`
```cpp
virtual void Save();
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Delegates to the internal save pass. That pass generates a new `ULimenStorageSaveData`, adds each valid item whose `ShouldSaveData()` returns true, and asks the configured save subsystem to write it to `SaveDataName`. If the save subsystem is unavailable, no disk write is attempted; a failed write logs a warning while retaining the generated in-memory data.

### `Load`
```cpp
virtual void Load();
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Delegates to the internal load pass. If current save data exists, it selects the callback for `GetStorageType()`. In `Dynamic` mode it first removes every currently stored, valid item whose `ShouldSaveData()` returns true, preserving non-saveable items. It then iterates records, skips records that cannot be read or whose class cannot be loaded as a storage item, and invokes the selected callback.

### `HasSavedData`
```cpp
virtual bool HasSavedData() const;
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** None.
* **Returns:** The `bHasSavedData` flag.
* **Behavior:** Reports whether initialization successfully found and cast an existing `ULimenStorageSaveData`. It is not updated by `Save()` after an initially missing save.

### `GetItems` (class-filtered)
```cpp
virtual TArray<ULimenStorageItem*> GetItems(TSubclassOf<ULimenStorageItem> Class) const;
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** `Class` — Requested base class; an unset value returns an empty array.
* **Returns:** Valid items for which `IsA(Class)` is true, in storage order.
* **Behavior:** Reserves capacity based on the collection size and filters out invalid object pointers.

### `GetItems` (typed template)
```cpp
template<typename ItemType = ULimenStorageItem>
TArray<ItemType*> GetItems() const;
```
* **Specifiers:** C++ template; `ItemType` must derive from `ULimenStorageItem` (`static_assert`).
* **Parameters:** None.
* **Returns:** Valid items cast to `ItemType*`.
* **Behavior:** Traverses the strong-reference array, includes objects passing `IsValid` and `IsA<ItemType>()`, and uses `CastChecked` for the final typed pointer. The implementation is inline in the public header.

### `GetItem` (typed template)
```cpp
template<typename ItemType>
ItemType* GetItem() const;
```
* **Specifiers:** C++ template; `ItemType` must derive from `ULimenStorageItem` (`static_assert`).
* **Parameters:** None.
* **Returns:** The first matching `ItemType*`, or `nullptr`.
* **Behavior:** Queries the non-template class lookup using `ItemType::StaticClass()` and casts the result.

### `GetItem` (typed class template)
```cpp
template<typename ItemType>
ItemType* GetItem(const TSubclassOf<ULimenStorageItem>& Class) const;
```
* **Specifiers:** C++ template; `ItemType` must derive from `ULimenStorageItem` (`static_assert`).
* **Parameters:** `Class` — Class filter passed to the non-template lookup.
* **Returns:** The first matching item cast to `ItemType*`, or `nullptr` if no class-filtered item exists or the cast fails.
* **Behavior:** Calls the non-template class lookup and applies `Cast<ItemType>` to its result.

### `GetItem` (class-filtered)
```cpp
ULimenStorageItem* GetItem(const TSubclassOf<ULimenStorageItem>& Class) const;
```
* **Specifiers:** C++ only.
* **Parameters:** `Class` — Requested class; an unset value returns `nullptr`.
* **Returns:** The first valid item for which `IsA(Class)` is true, or `nullptr`.
* **Behavior:** Scans the strong-reference array in order and returns immediately on the first match.

### `GetStorageType`
```cpp
virtual EStorageType GetStorageType() const;
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** None.
* **Returns:** The protected `StorageType` setting.
* **Behavior:** Returns the active load policy without modifying it.

### `AddItem`
```cpp
virtual void AddItem(ULimenStorageItem* NewItem);
```
* **Specifiers:** C++ only; protected and virtual.
* **Parameters:** `NewItem` — Object to retain; invalid pointers are ignored.
* **Returns:** Nothing.
* **Behavior:** Adds a strong object reference using `AddUnique`, so the same pointer is not inserted twice. This is protected for internal restoration and subclass use; it does not trigger a save.

### `RemoveItem`
```cpp
virtual void RemoveItem(ULimenStorageItem* NewItem);
```
* **Specifiers:** C++ only; protected and virtual.
* **Parameters:** `NewItem` — Object reference to remove.
* **Returns:** Nothing.
* **Behavior:** Removes the matching strong pointer from the storage array. It does not write the updated collection to disk.

### `GetCurrentSaveData`
```cpp
ULimenStorageSaveData* GetCurrentSaveData() const;
```
* **Specifiers:** C++ only; protected.
* **Parameters:** None.
* **Returns:** The current save-data object, or `nullptr` when the strong reference is empty.
* **Behavior:** Returns the raw pointer held by `CurrentSaveData`.

### `GenerateNewSaveData`
```cpp
ULimenStorageSaveData* GenerateNewSaveData();
```
* **Specifiers:** C++ only; protected.
* **Parameters:** None.
* **Returns:** A newly-created `ULimenStorageSaveData`.
* **Behavior:** Releases the previous current save-data reference if present, creates a new save object, retains it strongly, and returns it.

### `GetStorageItems`
```cpp
const TArray<TStrongObjectPtr<ULimenStorageItem>>& GetStorageItems() const;
```
* **Specifiers:** C++ only; protected.
* **Parameters:** None.
* **Returns:** A const reference to the owned item-reference array.
* **Behavior:** Exposes the backing collection to subclasses without copying or allowing mutation through the returned reference.

### `GetLoadFunctor`
```cpp
virtual const FLoadFunctor& GetLoadFunctor();
```
* **Specifiers:** C++ only; protected and virtual.
* **Parameters:** None.
* **Returns:** The callback stored for the current `GetStorageType()` value.
* **Behavior:** Uses `checkf` to assert that the map contains the selected policy, then returns that map entry.

## Lifecycle & Usage Notes

The adapters call `InitializeStorage` during subsystem initialization and `DeinitializeStorage` during teardown. The context and item collection are held by strong UObject references, but the save subsystem is held weakly. `InitializeStorage` requires a non-empty slot (explicit or derivable from a valid context) and a valid save subsystem; failures emit warnings and leave persistence uninitialized. If the named slot exists but does not yield a `ULimenStorageSaveData`, the implementation clears its save-subsystem reference and does not overwrite the slot. `Save()` always builds a new in-memory save-data object, but writes it only while the save-subsystem reference is valid. `DeinitializeStorage()` performs a final save pass before releasing items and references. Queries return arrays of raw UObject pointers, while the actual collection remains strongly referenced by the storage object.

For `Static` loads, records are matched against eligible items of the exact class. When there is one eligible candidate, its deterministic ID is not checked before the record is passed to `FObjectSaveData::LoadData`; with multiple candidates, the record ID is used to find a match. For `Dynamic` loads, all existing saveable items are removed before records are processed, while non-saveable items remain. Previously returned raw pointers to removed dynamic items should not be reused across `Load()`.

<!-- BUG: Static loading skips deterministic-ID matching when exactly one eligible item of the record's exact class exists and passes every record for that class to that candidate's FObjectSaveData::LoadData. -->

## Related
* [Item Storage](limen-storage-system-item-storage.md)
* [Quick Start](limen-storage-quickstart-item-storage.md)
* [`EStorageType`](limen-storage-api-e-storage-type.md)
* [`ULimenStorageSaveData`](limen-storage-api-ulimen-storage-save-data.md)