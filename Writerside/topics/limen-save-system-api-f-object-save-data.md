# FObjectSaveData

 | |
 :--- | :--- |
 **Module** | `LimenSaveSystem` |
 **Header** | `#include "SaveGames/LimenSaveData.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FObjectSaveData` stores the serialized `SaveGame` properties and class path for one `UObject`, along with the deterministic ID read from its `ILimenSaveObjectInterface`. A game can add this record to `ULimenSaveData`, then apply it later to a compatible object instance. It stores data for one already-existing object; it does not create, discover, or match objects by ID during loading.

The record uses `FObjectAndNameAsStringProxyArchive` with `ArIsSaveGame` enabled. Only properties selected for save-game serialization are included by this path. The captured ID is available through `GetDeterministicId()`, but `LoadData` does not use it to find or validate the target object.

## Properties

The record has no public or protected data members. Its private serialized fields are:

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ByteData` | `TArray<uint8>` | Empty | `UPROPERTY(SaveGame)` (private) | Serialized property archive for the target object. |
 `ObjectClass` | `FSoftClassPath` | Default-constructed | `UPROPERTY(SaveGame)` (private) | Class path used to validate the load target. |
 `DeterministicId` | `FName` | `NAME_None` by default | `UPROPERTY(SaveGame)` (private) | ID copied from `GetUniqueDeterministicId()` at capture time; not used to locate the object. |

## Functions

### `FObjectSaveData`
```cpp
FObjectSaveData();
explicit FObjectSaveData(UObject* InObject);
```
* **Specifiers:** C++ only; the default constructor is defaulted, and the capture constructor is `explicit`.
* **Parameters:** `InObject` — object implementing `ILimenSaveObjectInterface`; it must be valid.
* **Returns:** A default empty record, or a record captured from `InObject`.
* **Behavior:** The capture constructor calls `SaveObjectData`. An invalid/non-interface target reaches a `check` in that method rather than producing an empty record.

### `~FObjectSaveData`
```cpp
~FObjectSaveData();
```
* **Specifiers:** C++ only; defaulted.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Performs ordinary member destruction; no custom cleanup is implemented.

### `SaveObjectData`
```cpp
void SaveObjectData(UObject* InObject);
```
* **Specifiers:** C++ only.
* **Parameters:** `InObject` — valid object implementing `ILimenSaveObjectInterface`.
* **Returns:** Nothing.
* **Behavior:** Clears existing bytes, checks for the interface, calls `PreDataSaved`, serializes the object through a memory writer with the SaveGame archive flag, captures the class path and deterministic ID, then calls `PostDataSaved`. It does not call `ShouldSaveData`.

### `LoadData`
```cpp
bool LoadData(UObject* OutObject);
```
* **Specifiers:** C++ only.
* **Parameters:** `OutObject` — target that must implement the interface and be an instance of the captured class or a subclass.
* **Returns:** `false` if the target does not implement the interface, the saved class cannot be loaded, the target is not compatible, the byte array is empty, or the archive reports an error; otherwise `true`.
* **Behavior:** Validates the target and saved class, reads bytes through a SaveGame memory archive, calls `PreDataLoaded`, and serializes the data into the existing object. An archive error returns `false` before `PostDataLoaded`; on success, that hook runs and the method returns `true`. It does not call `ShouldLoadData` or use the stored deterministic ID to find the target.

### `GetObjectClass`
```cpp
const FSoftClassPath& GetObjectClass() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** A const reference to the saved class path.
* **Behavior:** Returns the stored path without loading or resolving the class.

### `GetDeterministicId`
```cpp
FName GetDeterministicId() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The stable ID captured from `ILimenSaveObjectInterface::GetUniqueDeterministicId()` when the record was saved.
* **Behavior:** Returns the stored ID. The record's `LoadData` method does not use it to locate or match the target object.

## Lifecycle & Usage Notes

Use the default constructor only for an empty record that will be populated later; otherwise construct from a valid saveable object or call `SaveObjectData`. `LoadData` applies state to an object supplied by caller code and does not instantiate one. Both save and load hooks are synchronous and execute around the property serialization.

## Related
* [Object and Actor Serialization](limen-save-system-system-object-serialization.md)
* [Quick Start](limen-save-system-quickstart-object-serialization.md)
* [`ULimenSaveData` API Reference](limen-save-system-api-ulimen-save-data.md)
* [`ILimenSaveObjectInterface` API Reference](limen-save-system-api-ilimen-save-object-interface.md)