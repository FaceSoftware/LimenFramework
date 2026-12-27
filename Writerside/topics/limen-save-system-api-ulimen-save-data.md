# ULimenSaveData

 | |
 :--- | :--- |
 **Module** | `LimenSaveSystem` |
 **Header** | `#include "SaveGames/LimenSaveData.h"` |
 **Inherits** | `USaveGame` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenSaveData` is the save-game object that groups actor and UObject records for persistence through Unreal's slot API. Game code is responsible for selecting the objects, capturing them into records, and later obtaining those records and applying them to existing targets. This class does not enumerate a world or create actors or objects during load.

Actor records are indexed and de-duplicated by their deterministic ID when added. Object records are appended without de-duplication. The container exposes records by actor name or array index and by object array index; it does not expose the arrays directly through public getters.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ActorSaveDataList` | `TArray<FActorSaveData>` | Empty | `UPROPERTY()`; protected | Actor records held by this save object. |
 `ObjectSaveDataList` | `TArray<FObjectSaveData>` | Empty | `UPROPERTY()`; protected | Object records held by this save object. |

## Functions

### `GetActorSaveData` (by name)
```cpp
bool GetActorSaveData(const FName& ActorName, FActorSaveData& OutSaveData) const;
```
* **Specifiers:** C++ only.
* **Parameters:** `ActorName` — captured actor name to find; `OutSaveData` — output record, assigned only when a match is found.
* **Returns:** `true` if a matching record is found; otherwise `false`.
* **Behavior:** Searches in array order and copies the first record whose `GetActorName()` equals `ActorName`.

### `GetActorSaveData` (by index)
```cpp
bool GetActorSaveData(const int Index, FActorSaveData& OutSaveData) const;
```
* **Specifiers:** C++ only.
* **Parameters:** `Index` — zero-based actor-record index; `OutSaveData` — output record, assigned only for a valid index.
* **Returns:** `true` for a valid index; otherwise `false`.
* **Behavior:** Validates the index with `IsValidIndex` and copies the stored record when valid.

### `GetActorSaveDataCount`
```cpp
uint32 GetActorSaveDataCount() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Number of actor records in the array.
* **Behavior:** Returns the array's current `Num()`.

### `GetObjectSaveData`
```cpp
bool GetObjectSaveData(const int32 Index, FObjectSaveData& OutSaveData) const;
```
* **Specifiers:** C++ only.
* **Parameters:** `Index` — zero-based object-record index; `OutSaveData` — output record, assigned only for a valid index.
* **Returns:** `true` for a valid index; otherwise `false`.
* **Behavior:** Validates the index with `IsValidIndex` and copies the stored record when valid.

### `GetObjectSaveDataCount`
```cpp
uint32 GetObjectSaveDataCount() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Number of object records in the array.
* **Behavior:** Returns the array's current `Num()`.

### `AddActorSaveData` (record)
```cpp
int32 AddActorSaveData(const FActorSaveData& ActorSaveData);
```
* **Specifiers:** C++ only.
* **Parameters:** `ActorSaveData` — captured or otherwise populated actor record.
* **Returns:** Index of the inserted or replaced record.
* **Behavior:** Finds an existing record using `FActorSaveData::operator==`, which compares deterministic IDs only. If none matches, appends the record; if one matches, replaces it at the existing index.

### `AddActorSaveData` (actor)
```cpp
int32 AddActorSaveData(AActor* ActorSaveData);
```
* **Specifiers:** C++ only.
* **Parameters:** `ActorSaveData` — valid actor implementing `ILimenSaveObjectInterface`.
* **Returns:** Index returned by the record overload.
* **Behavior:** Captures a new `FActorSaveData` from the pointer, then adds/replaces it. A null or incompatible actor is not handled as a normal failure; the record capture path uses `check` for the required interface.

### `AddObjectSaveData` (record)
```cpp
int32 AddObjectSaveData(const FObjectSaveData& ObjectSaveData);
```
* **Specifiers:** C++ only.
* **Parameters:** `ObjectSaveData` — object save record.
* **Returns:** Index of the newly appended record.
* **Behavior:** Appends the record; it does not compare IDs or replace another object entry.

### `AddObjectSaveData` (object)
```cpp
int32 AddObjectSaveData(UObject* ObjectSaveData);
```
* **Specifiers:** C++ only.
* **Parameters:** `ObjectSaveData` — valid object implementing `ILimenSaveObjectInterface`.
* **Returns:** Index returned by the record overload.
* **Behavior:** Captures an `FObjectSaveData` from the pointer and appends it. An invalid target reaches the record's `check` rather than returning an error value.

## Lifecycle & Usage Notes

Create this type as a `USaveGame` object (or subclass) and pass it to `ULimenSaveSubsystem` for slot persistence. Keep your own object references/identity mapping: loading a save container returns records but does not locate their corresponding live actors or objects. Actor-record replacement depends on deterministic IDs being stable and unique; the first matching ID is replaced.

## Related
* [Object and Actor Serialization](limen-save-system-system-object-serialization.md)
* [Quick Start](limen-save-system-quickstart-object-serialization.md)
* [`FActorSaveData` API Reference](limen-save-system-api-f-actor-save-data.md)
* [`FObjectSaveData` API Reference](limen-save-system-api-f-object-save-data.md)