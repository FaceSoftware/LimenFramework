# FActorSaveData

 | |
 :--- | :--- |
 **Module** | `LimenSaveSystem` |
 **Header** | `#include "SaveGames/LimenSaveData.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FActorSaveData` is a record of one saveable actor. Construction captures its `SaveGame` properties, transform, actor name, class, and deterministic ID. The record can be stored in `ULimenSaveData`, queried by name or ID-based equality, and applied to an already-existing actor. It does not spawn actors or search a world for a matching target.

The actor's serialized properties are written with a memory archive whose `ArIsSaveGame` flag is enabled. The transform and identifying metadata are stored separately. After successful property deserialization, `LoadData` also applies the saved transform using `TeleportPhysics`; the result of `SetActorTransform` is ignored, so a static or missing root component may prevent movement without making the load fail.

## Properties

There are no public data members. The protected serialization helpers operate on these private serialized fields:

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ByteData` | `TArray<uint8>` | Empty | `UPROPERTY(SaveGame)` (private) | Serialized actor `SaveGame` property data. |
 `ActorTransform` | `FTransform` | Default transform | `UPROPERTY(SaveGame)` (private) | Transform captured by `SaveActorData`, returned by `GetActorTransform`, and applied by `LoadData` after successful property deserialization. |
 `ActorName` | `FName` | `NAME_None` by default | `UPROPERTY(SaveGame)` (private) | Captured actor name, used by `ULimenSaveData` name lookup. |
 `ActorClass` | `TObjectPtr<UClass>` | Null | `UPROPERTY(SaveGame)` (private) | Captured class; its non-null state defines record validity. |
 `DeterministicId` | `FName` | `NAME_None` by default | `UPROPERTY(SaveGame)` (private) | Stable ID from `GetUniqueDeterministicId`; used for actor record replacement and matching. |

## Functions

### `FActorSaveData`
```cpp
FActorSaveData();
explicit FActorSaveData(AActor* SaveActor);
```
* **Specifiers:** C++ only; default constructor is defaulted, capture constructor is `explicit`.
* **Parameters:** `SaveActor` — valid actor implementing `ILimenSaveObjectInterface`.
* **Returns:** An empty record or a record captured from the actor.
* **Behavior:** The capture constructor calls `SaveActorData`. The capture implementation checks for the interface with `check`; null or non-interface input is not handled as a recoverable failure.

### `~FActorSaveData`
```cpp
~FActorSaveData();
```
* **Specifiers:** C++ only; defaulted.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Performs ordinary member destruction; no custom cleanup is implemented.

### `GetActorTransform`
```cpp
FTransform GetActorTransform() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** A copy of the captured transform.
* **Behavior:** Returns the stored transform, which `LoadData` applies after successful property deserialization.

### `GetActorName`
```cpp
FName GetActorName() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The captured actor name.
* **Behavior:** Returns the stored `FName`; the save container uses it when servicing name-based actor-record lookup.

### `GetActorClass`
```cpp
UClass* GetActorClass() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The stored class pointer, or null for an uninitialized record.
* **Behavior:** Returns `ActorClass.Get()` without loading a class.

### `GetDeterministicId`
```cpp
FName GetDeterministicId() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The captured deterministic ID.
* **Behavior:** Returns the ID copied from the actor's interface during capture.

### `LoadData`
```cpp
bool LoadData(AActor* Actor);
```
* **Specifiers:** C++ only.
* **Parameters:** `Actor` — target actor. A null pointer is ignored; a non-null target must implement `ILimenSaveObjectInterface`.
* **Returns:** `false` for a null actor or archive error; otherwise returns the protected loader's result.
* **Behavior:** Returns `false` for null. Otherwise calls `LoadActorData`, which checks the interface, calls `PreDataLoaded`, deserializes the saved property bytes, and returns `false` on an archive error before applying the saved transform or calling `PostDataLoaded`. On successful deserialization it applies the saved transform with `TeleportPhysics`, ignores the transform operation's result, calls `PostDataLoaded`, and returns `true`.

### `operator==` (record)
```cpp
bool operator==(const FActorSaveData& Other) const;
```
* **Specifiers:** C++ only.
* **Parameters:** `Other` — another record.
* **Returns:** Whether the two records have equal deterministic IDs.
* **Behavior:** Compares only IDs; it does not compare the class, name, transform, or bytes. Two empty records with the same default ID therefore compare equal.

### `operator==` (actor)
```cpp
bool operator==(AActor* Other) const;
```
* **Specifiers:** C++ only.
* **Parameters:** `Other` — actor to compare; null or an actor without the save interface does not match.
* **Returns:** `true` only if the actor is a valid interface implementation, is an instance of the captured class, and reports the same deterministic ID.
* **Behavior:** Rejects null, converts the actor to the interface, checks class compatibility with `IsA`, then compares the IDs.

### `IsValid`
```cpp
bool IsValid() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** `true` if `ActorClass` is non-null.
* **Behavior:** Does not validate the byte data, deterministic ID, actor name, or transform.

### `operator bool`
```cpp
explicit operator bool() const;
```
* **Specifiers:** C++ only; explicit conversion operator.
* **Parameters:** None.
* **Returns:** The result of `IsValid()`.
* **Behavior:** Provides an explicit truth test for whether the record has a class pointer.

### `operator!`
```cpp
bool operator!() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The inverse of `IsValid()`.
* **Behavior:** Reports invalidity according only to the stored class pointer.

### Protected capture and serialization helpers

```cpp
const TArray<uint8>& GetByteData() const;
void SetByteData(const TArray<uint8>& NewData);
void SetActorTransform(const FTransform& InActorTransform);
void SetActorName(const FName& InActorName);
void SaveActorData(AActor* InActor);
bool LoadActorData(AActor* InActor);
```
* **Specifiers:** C++ only; protected.
* **Parameters:** `NewData`, `InActorTransform`, and `InActorName` replace their corresponding stored values; `InActor` is expected to be a valid interface implementation.
* **Returns:** `GetByteData` returns a const reference to the byte array; `LoadActorData` returns `false` if the archive reports an error and otherwise returns `true`. The setters and save helper return nothing.
* **Behavior:** The accessors/setters expose stored bytes and metadata to derived record types. `SaveActorData` checks the interface, calls `PreDataSaved`, serializes properties, captures transform/name/class/ID, and calls `PostDataSaved`. `LoadActorData` checks the interface, calls `PreDataLoaded`, deserializes the property bytes, returns early on archive error, then applies the saved transform and calls `PostDataLoaded` on success. A failed transform application does not affect its return value.

## Lifecycle & Usage Notes

Capture only after the actor has its final stable deterministic ID. The record matches actor records using that ID, while the separate name lookup uses `ActorName`. The load target must already exist and implement the interface; `LoadData(nullptr)` is a no-op, but a non-null incompatible target reaches a `check` in `LoadActorData`.

## Related
* [Object and Actor Serialization](limen-save-system-system-object-serialization.md)
* [Quick Start](limen-save-system-quickstart-object-serialization.md)
* [`ULimenSaveData` API Reference](limen-save-system-api-ulimen-save-data.md)
* [`ILimenSaveObjectInterface` API Reference](limen-save-system-api-ilimen-save-object-interface.md)