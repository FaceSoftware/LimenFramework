# Game Save Subsystem

| | |
| :--- | :--- |
| **Module** | `LimenGameSaves` |
| **Entry Point** | `ULimenGameSaveSubsystem` (`UGameInstanceSubsystem`) |
| **Dependencies** | `LimenSaveSystem`, `LimenModals`, `LimenLevels`, `DeveloperSettings`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

This system gives a game one place to save and restore its progress. Gameplay code asks the subsystem to save or load. The subsystem decides what goes into the payload (through [save handlers](limen-game-saves-system-save-handlers.md)), delegates disk access to `ULimenSaveSubsystem`, reports state changes, and shows an error modal on failure.

It lives for as long as the game instance, so the loaded payload and the pending-load flag survive map travel.

Use it for the game-progress save. It handles exactly one hard-coded slot, so it is not suited to multiple save slots or profiles, or to settings data. For an arbitrary `ULimenSaveData` object in a slot of your choice, use `ULimenSaveSubsystem` from [LimenSaveSystem](limen-save-system-overview.md).

| Property of the save | Value |
| :--- | :--- |
| Slot name | `GameSaves/GameSlot01` |
| User index | `0` |
| File used by the automation tests | `<ProjectSavedDir>/SaveGames/GameSaves/GameSlot01.sav` |

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ULimenGameSaveSubsystem`](limen-game-saves-api-ulimen-game-save-subsystem.md) | Orchestrates save, load, and delete, owns the current payload, and broadcasts state. |
| [`ULimenGameSaveData`](limen-game-saves-api-ulimen-game-save-data.md) | The payload, derived from `ULimenSaveData`. |
| [`ULimenGameSavesDeveloperSettings`](limen-game-saves-api-ulimen-game-saves-developer-settings.md) | Lists the handler classes, the two failure modals, and the PIE auto-load flag. |
| [`ULimenSavesHandler`](limen-game-saves-api-ulimen-saves-handler.md) | Captures and restores gameplay data. See [Save Handlers](limen-game-saves-system-save-handlers.md). |
| `ULimenSaveSubsystem` | External. Performs the disk read and write. |
| `ULimenModalsSubsystem` | External. Displays the failure modals. |
| `ULimenLevelManagerSubsystem` | External. Opens the main menu after a failed restore. |
| `ULimenLevelsDeveloperSettings` | External. Provides the game level index for a world. |

### Payload

| Member of `ULimenGameSaveData` | Type | Meaning |
| :--- | :--- | :--- |
| `StoredSaveHandlers` | `TArray<FObjectSaveData>` | One serialized record per configured handler, in settings order. |
| `GameLevelIndex` | `int32` | `ULimenLevelsDeveloperSettings::GetGameLevelIndex` of the world that was saved. |

Each save builds a **new** payload. Nothing is merged from the previous one, so data that no handler captures this time is lost. That includes data for actors that exist only in other levels, unless your handler carries it forward itself.

The module writes `GameLevelIndex` but never reads it. Loading does not open a level. Your game must read the value and travel.

### Project Settings

The settings appear under **Project Settings > Game > Limen - Game Saves**. The class uses the `Limen` config hierarchy, under the section `[/Script/LimenGameSaves.LimenGameSavesDeveloperSettings]`.

| Property | Type | Default | Effect |
| :--- | :--- | :--- | :--- |
| `SaveHandlers` | `TArray<TSoftClassPtr<ULimenSavesHandler>>` | Empty | Handlers run on each save. |
| `LoadGameFailedModalParams` | `FModalParams` | "Save Data Corrupted" / "Something went wrong loading the save data." | Modal shown when a handler cannot restore its data. |
| `SaveGameFailedModalParams` | `FModalParams` | "Save Error" / "Something went wrong saving game data." | Modal shown when a save fails. |
| `bAutoLoadGameOnBeginPlay` | `bool` | `false` | Testing aid. Schedules a load for the first world of a Play-In-Editor session. |

The class is declared `UCLASS(Config="Limen")` without `DefaultConfig`. To share values with your team and packaged builds, put them in `Config/DefaultLimen.ini`.

<!-- TODO: verify whether edits made in the Project Settings window are written to Config/DefaultLimen.ini or only to the local Saved config -->

### Delegates

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnGameDataLoaded` | `FGameSaveDelegate()`, C++ only | After every handler has applied its data successfully. |
| `OnGameSaveStateChanged` | `FGameSaveState(ESaveState SaveState)`, `BlueprintAssignable` | On each state change listed below. |

`ESaveState` is declared outside this module. The module's sources get it through `LimenSaveSystem` headers such as `Subsystems/LimenSaveSubsystem.h`.

<!-- TODO: verify which LimenSaveSystem header declares ESaveState -->

| Situation | Sequence |
| :--- | :--- |
| Successful save | `Saving`, `SavingComplete` |
| A handler cannot capture its data | `SavingFailed` (no `Saving` first) |
| The write is rejected or fails | `Saving`, `SavingFailed` |
| Successful load | `Loading`, `LoadingComplete`, then `OnGameDataLoaded` |
| Load with no save file | `Loading`, `LoadingFailed`, then the sequence of a save |
| Load of an unreadable file | `Loading`, `LoadingFailed` |
| A handler cannot restore its data | `Loading`, `LoadingComplete`, `LoadingFailed` |

`LoadingComplete` means only that the file was read. It fires **before** the handlers change the world. Use `OnGameDataLoaded` to react to restored gameplay state.

### Public interface

| Function | Blueprint | Behavior |
| :--- | :--- | :--- |
| `void SaveCurrentGame(UObject* Caller)` | Callable | Resolves the world from `Caller` (asserts if it cannot) and saves. |
| `void SaveCurrentGame(UWorld* InWorld)` | No | Saves, using the subsystem world when null. |
| `void LoadCurrentGame(UObject* Caller)` | Callable | Resolves the world from `Caller` and loads. |
| `void LoadCurrentGame(UWorld* InWorld)` | No | Loads, using the subsystem world when null. |
| `virtual void ScheduleGameLoadOnMapChange()` | Callable | Sets the pending-load flag. |
| `bool HasLoadedGameData() const` | Callable | Returns the loaded flag. |
| `bool DoesSavedDataExist() const` | Callable | Whether the slot exists. It does not validate the file. |
| `void DeleteGameSave()` | Callable | Deletes the slot. |
| `const ULimenGameSaveData* GetCurrentGameSaveData() const` | Callable | The held payload, possibly `nullptr`. |
| `bool IsGameLoadScheduled() const` | Callable | Returns the pending-load flag. |

`ScheduleGameLoadOnMapChange` declares `meta=(WorldContext="Caller")` but has no `Caller` parameter.

## Lifecycle & Data Flow

### 1. Initialization

`Initialize` runs when the game instance creates its subsystems:

1. Initializes `ULimenSaveSubsystem` as a dependency, caches it, and asserts with `check` that it exists.
2. Binds `FWorldDelegates::OnWorldInitializedActors` and `FWorldDelegates::OnPostWorldInitialization`.
3. Sets the pending-load flag only if `bAutoLoadGameOnBeginPlay` is `true` **and** the game instance's world context is `EWorldType::PIE`. In standalone and packaged games the setting does nothing.
4. Reads the slot synchronously into the current payload. This does **not** apply anything to the world.

The `Loading` and `LoadingComplete` / `LoadingFailed` broadcasts from step 4 happen before other code can bind, so do not wait for them. After startup, `GetCurrentGameSaveData()` returns the payload from disk, or `nullptr` if it could not be read.

### 2. Runtime Execution

#### Save

`SaveCurrentGame` returns without any notification when the subsystem is deinitialized, a save is already in progress, or `ULimenSaveSubsystem` is missing or busy. Otherwise:

1. Selects the target world (the argument, or the subsystem's world when null) and asserts that it is valid.
2. Keeps the current payload as the "previous" payload and creates a new `ULimenGameSaveData`.
3. Records `GameLevelIndex`.
4. Runs each configured handler: load the class synchronously, create the handler, call `SaveDataFrom` with the target world, serialize it into an `FObjectSaveData`, and destroy it. Empty entries are skipped. An unresolvable or abstract class, or a `false` return, fails the whole save.
5. Broadcasts `Saving` and calls `ULimenSaveSubsystem::SaveDataAsync`.
6. On completion, broadcasts `SavingComplete` or `SavingFailed`. On failure it restores the previous payload in memory and shows `SaveGameFailedModalParams`.

Only the write is asynchronous. Handler capture runs immediately on the calling thread. While the write is pending, `GetCurrentGameSaveData()` returns the new payload, not yet confirmed on disk. A successful save does not change the loaded flag.

#### Load

`LoadCurrentGame` has the same guard as saving. Otherwise:

1. Broadcasts `Loading` and reads the slot **synchronously**.
2. Broadcasts `LoadingComplete` or `LoadingFailed`. A failed read also clears the loaded flag and keeps the previous in-memory payload.
3. If the read failed and no save file exists, it **creates a new save** from the target world by calling `SaveCurrentGame`. Then it returns.
4. If the read failed and a file exists, it returns. No modal is shown.
5. For each stored record: load the handler class, create the handler, deserialize the record into it, and call `LoadDataTo` with the target world.
6. If any record fails: broadcasts `LoadingFailed`, clears the loaded flag, and shows `LoadGameFailedModalParams`. When the modal is dismissed, with either response, the subsystem calls `ULimenLevelManagerSubsystem::OpenMainMenu`.
7. On success: sets the loaded flag and broadcasts `OnGameDataLoaded`. When `bAutoLoadGameOnBeginPlay` is `false`, it also clears the pending-load flag, which cancels a load scheduled earlier.

The handler list used for loading comes from the **save file**, not from Project Settings.

#### Deferred load on map change

```
ScheduleGameLoadOnMapChange()             sets the pending flag
  -> new world, OnPostWorldInitialization   clears the loaded flag
  -> OnWorldInitializedActors               clears the pending flag
       -> world already begun play: LoadCurrentGame now
       -> otherwise: LoadCurrentGame on OnWorldBeginPlay
```

This works in every build and does not depend on `bAutoLoadGameOnBeginPlay`. Each call covers one map change. Worlds belonging to another game instance are ignored.

The first world of the same game instance to initialize its actors consumes the flag, including an intermediate or loading map.

#### Delete

`DeleteGameSave` calls `UGameplayStatics::DeleteGameInSlot`. It does not clear the in-memory payload or the loaded flag, broadcasts nothing, and does not check for a pending write.

### 3. Teardown

`Deinitialize` marks the subsystem as deinitialized, clears the in-progress flag, releases the previous payload, and removes the world delegates. A save that completes afterwards is ignored: no state change, delegate, or modal. The completion callback holds only a weak pointer to the subsystem.

## Decoupling & Extension Points

* **Save handlers** are the main extension point. Add gameplay data by writing a handler and listing it in Project Settings, without changing this module.
* **Delegates** let UI and gameplay observe the system.
* **Modal text** is configurable through the two `FModalParams` settings.
* `ScheduleGameLoadOnMapChange` is `virtual`.

The subsystem implements `ILimenSaveObjectInterface`: `ShouldSaveData` and `ShouldLoadData` return `true`, the four `Pre`/`Post` callbacks are empty, and `GetUniqueDeterministicId` returns the class name. Nothing in this module serializes the subsystem itself. The header comment calls these methods final, but they are not declared `final`.

## Limitations & Edge Cases {id="limitations-edge-cases"}

* **One slot.** The slot name and user index are fixed.
* **Silent rejection.** `SaveCurrentGame` and `LoadCurrentGame` return `void`. A rejected request produces no delegate.
* **Shared backend.** A pending operation started by any other user of `ULimenSaveSubsystem` also causes rejection.
* **No state getter.** The current `ESaveState` is only available through the delegate.
* **Re-entrancy.** Do not call save or load synchronously from a `Loading`, `LoadingComplete`, or `LoadingFailed` listener. A save started there replaces the payload that the load is about to apply. Defer it to the next tick.
* **First-run save.** `LoadCurrentGame` with no file writes one from the current world state. This also applies to the PIE auto-load.
* **Partial restore.** Records applied before a failing one stay applied.
* **Hitches.** The disk read and handler class loading are synchronous.
* **Local only.** The module replicates nothing.

<!-- TODO: verify whether an unreadable existing save file is meant to skip the "Save Data Corrupted" modal -->
<!-- TODO: verify that ULimenSaveSubsystem delivers the async completion on the game thread, and whether it requires ULimenThreadPoolSubsystem -->

## Related

* [Quick Start: Game Save Subsystem](limen-game-saves-quickstart-save-subsystem.md)
* [Save Handlers](limen-game-saves-system-save-handlers.md)
* [Module Overview](limen-game-saves-overview.md)
