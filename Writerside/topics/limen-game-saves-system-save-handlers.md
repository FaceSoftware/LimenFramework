# Save Handlers

| | |
| :--- | :--- |
| **Module** | `LimenGameSaves` |
| **Entry Point** | `ULimenSavesHandler` subclasses listed in `ULimenGameSavesDeveloperSettings::SaveHandlers` |
| **Dependencies** | `LimenSaveSystem`, `CoreUObject`, `Engine`, `LimenCore` (logging) |

## Overview & Problem Solved

The [Game Save Subsystem](limen-game-saves-system-save-subsystem.md) does not know what your game needs to persist. A save handler is a short-lived object that answers that question: it pulls data from the world into its own `SaveGame` properties when saving, and pushes it back when loading.

Write one handler per feature area (for example pickups, objectives, or inventory). The subsystem never changes when you add one.

The base class is `Abstract` and collects **nothing** on its own: it only stores the world. Your subclass does the gathering, and it may also copy plain data from objects that do not implement `ILimenSaveObjectInterface`.

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ULimenSavesHandler`](limen-game-saves-api-ulimen-saves-handler.md) | Abstract base for capture and restore. Implements `ILimenSaveObjectInterface`. |
| [`ULimenGameSaveSubsystem`](limen-game-saves-api-ulimen-game-save-subsystem.md) | Creates, runs, serializes, and destroys handlers. |
| [`ULimenGameSavesDeveloperSettings`](limen-game-saves-api-ulimen-game-saves-developer-settings.md) | Holds the list of handler classes used when saving. |
| `FObjectSaveData` | External. Serialized record of one handler: its class and bytes. |
| `FActorSaveData` | External. Serialized record of one actor, used inside handlers. |
| `ILimenSaveObjectInterface` | External. Eligibility, lifecycle callbacks, and deterministic ID of a saved object. |

### `ULimenSavesHandler` members

| Member | Base behavior |
| :--- | :--- |
| `virtual bool SaveDataFrom(UWorld* World)` | Stores the world. Returns whether it is valid. |
| `virtual bool LoadDataTo(UWorld* World)` | Stores the world. Returns whether it is valid. |
| `virtual UWorld* GetWorld() const override final` | Returns the stored world. Raises an `ensure` if there is none. |
| `bool DoesListContainDuplicatedDeterministicIds(TArray<FActorSaveData>& InData) const` | Returns `true` on the first repeated ID and logs an error to `LogLimen`. Records with no ID are logged as warnings and skipped. |
| `ShouldSaveData()`, `ShouldLoadData()` | Return `true`. |
| `PreDataSaved()`, `PostDataSaved()`, `PreDataLoaded()`, `PostDataLoaded()` | Empty. |
| `GetUniqueDeterministicId()` | Returns `NAME_None`. |

The only private member is `WorldContext`, a `TWeakObjectPtr<UWorld>`.

Only `GetWorld` is declared `final`; the other methods can be overridden. Nothing in this module calls `ShouldSaveData` or `ShouldLoadData` on handlers, or calls `DoesListContainDuplicatedDeterministicIds`. Call the latter from your handler if you match records by ID.

## Lifecycle & Data Flow

### 1. Initialization

Handlers are not created at startup and are not kept between operations. The subsystem creates a new instance, with itself as outer, each time a handler is needed. The `world` passed to `SaveDataFrom` and `LoadDataTo` is the target world of the `SaveCurrentGame` or `LoadCurrentGame` request.

### 2. Runtime Execution

#### Saving

For each entry in `SaveHandlers`, in order:

1. An empty entry is skipped.
2. The class is loaded synchronously. A class that cannot be loaded, or is abstract, fails the save.
3. A handler is created.
4. `SaveDataFrom(World)` runs. Returning `false` fails the save.
5. The handler is serialized into an `FObjectSaveData`.
6. The handler is destroyed.

The records are assigned to the payload's `StoredSaveHandlers` only when every handler succeeds.

#### Loading

For each record in the **saved file**, in the order saved:

1. The handler class is loaded from the recorded path. An empty, missing, or abstract class fails the load.
2. A new handler is created.
3. `FObjectSaveData::LoadData` deserializes the record into it. It returns `false` for invalid data, such as a truncated record.
4. `LoadDataTo(World)` runs. Returning `false` fails the load.
5. The handler is destroyed.

Deserialization happens **before** `LoadDataTo`. The module's tests expect `PostDataLoaded` to be called once during a successful step 3, when `GetWorld()` is not yet available.

#### What gets persisted

* `UPROPERTY(SaveGame)` members of the handler, including containers and structs such as `TArray<FActorSaveData>`.
* Anything a `Serialize` override writes when `Ar.IsSaveGame()` is `true`, as one of the module's test handlers does.

In the module's world test, `FActorSaveData(Actor)` records an actor's `SaveGame` properties, class, transform, and deterministic ID. The test handler spawns the actor from `GetActorClass()` and `GetActorTransform()`, and `LoadData(Actor)` then restores the properties and calls `PostDataLoaded` once.

<!-- TODO: verify in LimenSaveSystem whether FObjectSaveData and FActorSaveData call PreDataSaved/PostDataSaved/PreDataLoaded, honor ShouldSaveData/ShouldLoadData, and whether FActorSaveData::LoadData applies the transform -->

### 3. Teardown

The subsystem calls `ConditionalBeginDestroy` as soon as a handler has finished, on success and on failure. Do not keep references to a handler or start latent work on it.

## Decoupling & Extension Points

* `SaveDataFrom` and `LoadDataTo` are the two methods to override. Call `Super` first so that `GetWorld()` works.
* Handlers are referenced by soft class path, so the module has no compile-time dependency on your game.
* `SaveDataFrom` and `LoadDataTo` are not exposed to Blueprint, so gathering logic has to be written in C++.
* Each handler owns its data format. Handlers do not see each other.

## Limitations & Edge Cases

* **Renaming or removing a handler class** breaks existing saves: its records fail to load. Removing it from Project Settings alone does not stop old records from being restored.
* **Adding a handler** has no effect on saves made earlier.
* **All or nothing on save, not on load.** One failing handler cancels the whole save, but on load the handlers that already ran stay applied.
* **Duplicate entries.** A class listed twice runs twice.
* **Threading.** Handlers run synchronously on the thread that requested the operation.
* **Level changes.** A handler only sees loaded actors, and each save starts from an empty payload. Carrying data for other levels forward is your responsibility.

## Related

* [Quick Start: Save Handlers](limen-game-saves-quickstart-save-handlers.md)
* [Game Save Subsystem](limen-game-saves-system-save-subsystem.md)
* [Module Overview](limen-game-saves-overview.md)
