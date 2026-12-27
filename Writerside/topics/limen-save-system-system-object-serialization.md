# Object and Actor Serialization

 | |
 :--- | :--- |
 **Module** | `LimenSaveSystem` |
 **Entry Point** | `ULimenSaveData` |
 **Dependencies** | `Core`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

A slot needs a flat, persistent description of the gameplay state you care about. This system provides it: an object opts in by implementing `ILimenSaveObjectInterface`, and its `UPROPERTY(SaveGame)` values are serialized into a byte array stored alongside the object's class and a deterministic identifier.

Use it when state lives on actors or `UObject`s that already exist, or that you can recreate yourself. If your save is plain data (score, unlock flags), you do not need records at all: add `UPROPERTY` fields to a `ULimenSaveData` subclass and use [Slot Persistence](limen-save-system-system-slot-persistence.md) directly.

This system only captures and applies single records. Finding the objects, matching records to them, and respawning missing actors are the caller's job.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ILimenSaveObjectInterface`](limen-save-system-api-ilimen-save-object-interface.md) | Opt-in contract: two filter queries, four before/after hooks, and the deterministic identifier. |
 [`FActorSaveData`](limen-save-system-api-f-actor-save-data.md) | One actor: `SaveGame` bytes, transform, name, class, and identifier. |
 [`FObjectSaveData`](limen-save-system-api-f-object-save-data.md) | One `UObject`: `SaveGame` bytes, class path, and identifier. |
 [`ULimenSaveData`](limen-save-system-api-ulimen-save-data.md) | `USaveGame` holding `ActorSaveDataList` and `ObjectSaveDataList`. |
 [`FLimenSerialization`](limen-save-system-api-f-limen-serialization.md) | Inline helpers that convert a `bool` to the `FName` `1` or `0` and back. Nothing in this module calls them. |

### The interface contract

 Method | Called by the module? | When |
 :--- | :--- | :--- |
 `ShouldSaveData()` | **No** | Filter for your own capture loop. |
 `ShouldLoadData()` | **No** | Filter for your own restore loop. |
 `PreDataSaved()` | Yes | Before the object is serialized. |
 `PostDataSaved()` | Yes | After the bytes and metadata are captured. |
 `PreDataLoaded()` | Yes | Before saved bytes are applied. |
 `PostDataLoaded()` | Yes | After saved bytes are applied. |
 `GetUniqueDeterministicId()` | Yes | During capture, and by `FActorSaveData::operator==(AActor*)`. |

All seven methods are pure virtual, so an implementer must define each one. None is a `UFUNCTION`, so the contract is C++ only: implement it on a C++ class. Blueprint subclasses of that class are still saved, including their variables that have the **SaveGame** flag.

### What a record contains

 Data | `FActorSaveData` | `FObjectSaveData` |
 :--- | :--- | :--- |
 `SaveGame` property bytes | Yes | Yes |
 Class | `TObjectPtr<UClass>`, read with `GetActorClass()` | `FSoftClassPath`, read with `GetObjectClass()` |
 Deterministic identifier | Yes, read with `GetDeterministicId()` | Yes, read with `GetDeterministicId()` |
 Transform and name | Yes | No |

Both record types serialize through `FObjectAndNameAsStringProxyArchive` with `ArIsSaveGame = true`. Only properties marked `SaveGame` are captured, and object and name references are written as strings. A reference to an object created at runtime may therefore not resolve after a reload.

An actor's `Serialize` does not include the properties of its components. To save component state, implement the interface on the component and capture it as an object record.

## Lifecycle & Data Flow

1. **Initialization:** There is none. No subsystem or registry is involved. You create a `ULimenSaveData` with `NewObject` when you want to capture.
2. **Capture an actor:** `AddActorSaveData(AActor*)` builds an `FActorSaveData`:
   1. Asserts that the actor implements the interface.
   2. Calls `PreDataSaved()`.
   3. Serializes the actor, then stores the bytes, `GetTransform()`, `GetFName()`, the class, and `GetUniqueDeterministicId()`.
   4. Calls `PostDataSaved()`.
   5. Replaces the existing record with the **same identifier**, or appends a new one. Returns the index.
3. **Capture an object:** `AddObjectSaveData(UObject*)` asserts on the interface, calls `PreDataSaved()`, serializes, stores the class path and identifier, and calls `PostDataSaved()`. It **always appends**.
4. **Persist:** [Slot Persistence](limen-save-system-system-slot-persistence.md) writes the `ULimenSaveData`, including both lists and any properties of your subclass.
5. **Look up:** `GetActorSaveData(Index, Out)` or `GetActorSaveData(ActorName, Out)` copies a record out. `GetObjectSaveData(Index, Out)` does the same for objects. Each returns `false` when nothing matches. The name overload returns the first record with that actor name.
6. **Restore an actor:** `FActorSaveData::LoadData(AActor*)` returns `false` for a null actor. Otherwise it:
   1. Asserts that the actor implements the interface.
   2. Calls `PreDataLoaded()`.
   3. Deserializes the bytes into the actor. On an archive error it returns `false` without applying the transform or calling `PostDataLoaded()`.
   4. Calls `SetActorTransform` with the saved transform, without sweeping and with `ETeleportType::TeleportPhysics`. The result is ignored.
   5. Calls `PostDataLoaded()` and returns `true`.
7. **Restore an object:** `FObjectSaveData::LoadData(UObject*)` returns `false` if the object is null or does not implement the interface, the saved class cannot be loaded, the object is not of that class or a subclass, or there are no bytes. Otherwise it calls `PreDataLoaded()`, deserializes, returns `false` on an archive error (skipping `PostDataLoaded()`), and finally calls `PostDataLoaded()` and returns `true`.
8. **Teardown:** Records are value types inside the save object and are garbage collected with it.

All hooks run synchronously inside your call. The module does not tie them to `BeginPlay` or any other engine event.

<warning>
<p><code>FActorSaveData::LoadData()</code> checks neither the class nor the identifier, and does not check up front that the record is valid or has bytes. Match the record first with <code>Record == Actor</code>, which compares both the class (subclasses are accepted) and the identifier.</p>
</warning>

<note>
<p>An actor with a static or missing root component may not move when its record is loaded. <code>LoadData()</code> still returns <code>true</code>.</p>
</note>

## Decoupling & Extension Points

- **Interface opt-in.** Save code depends only on `ILimenSaveObjectInterface`, not on concrete gameplay classes.
- **Hooks.** Use `PreDataSaved()` to copy transient state into `SaveGame` properties, and `PostDataLoaded()` to rebuild visuals or runtime state from them.
- **`ULimenSaveData` subclass.** Add your own `UPROPERTY` fields, such as a `TMap<FName, FObjectSaveData>` keyed by identifier. The two record lists are `protected`, so a subclass can also add removal or identifier lookup helpers.
- **`FActorSaveData` protected members.** `GetByteData`, `SetByteData`, `SetActorTransform`, `SetActorName`, `SaveActorData`, and `LoadActorData` are available to derived structs. `ULimenSaveData` stores records by value as `FActorSaveData`, so extra fields of a derived struct are not kept in its list.
- **Respawning.** `GetActorClass()` and `GetActorTransform()` give you what you need to spawn an actor that no longer exists, and `FObjectSaveData::GetObjectClass()` does the same for objects. Make sure the new instance reports the saved identifier.

## Limitations & Edge Cases

- **Identifiers must be unique.** Actor records are replaced by identifier alone, so two actors that return the same value, including `NAME_None`, overwrite each other even if their classes differ.
- **Assertions.** Capturing a null object, or one without the interface, fails a `check`. So does `FActorSaveData::LoadData` on an actor without the interface.
- **Partial loads.** A load that fails with an archive error may leave the target partially deserialized. `PreDataLoaded()` has already run and `PostDataLoaded()` does not.
- **No identifier lookup.** `ULimenSaveData` cannot search by identifier. Read the records by index and compare `GetDeterministicId()`.
- **No removal.** `ULimenSaveData` has no public remove or clear function. If you reuse one instance, records of destroyed actors stay in it, and object records accumulate duplicates. Create a new instance for each full capture.
- **Validity.** `IsValid()`, `operator bool`, and `operator!` test only whether the record has an actor class. A record whose class was deleted or renamed can load as invalid.
- **`operator==`.** Comparing two `FActorSaveData` records compares identifiers only.
- **No versioning.** The records carry no version number or migration hook.
- **Threading.** Capture and restore touch live `UObject`s; call them on the game thread.

## Related

* [Quick Start: Object and Actor Serialization](limen-save-system-quickstart-object-serialization.md)
* [Slot Persistence](limen-save-system-system-slot-persistence.md)
* [Module Overview](limen-save-system-overview.md)
