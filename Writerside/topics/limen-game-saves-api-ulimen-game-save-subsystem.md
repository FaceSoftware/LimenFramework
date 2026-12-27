# ULimenGameSaveSubsystem

 | |
 :--- | :--- |
 **Module** | `LimenGameSaves` |
 **Header** | `#include "Subsystems/LimenGameSaveSubsystem.h"` |
 **Inherits** | `UGameInstanceSubsystem`, `ILimenSaveObjectInterface` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenGameSaveSubsystem` is the game-instance-wide entry point for the module's single game-progress save slot. During subsystem initialization it reads the slot into the in-memory `ULimenGameSaveData` payload, but does not apply the payload to gameplay; callers use `LoadCurrentGame` when world data should be restored. It creates configured handler objects to capture or restore data, delegates persistence to `ULimenSaveSubsystem`, and publishes operation state through delegates. Callers should acquire it from their game instance rather than constructing it.

Saving builds a new payload containing the current level index and configured handler records, then submits an asynchronous write to `GameSaves/GameSlot01` for user index `0`. Loading reads that slot synchronously into the payload, then uses its handler records to apply the data. A failed handler setup triggers the configured load-failure modal; save failure restores the prior payload and attempts to show the configured save-failure modal. Save/load operations are guarded against overlap and against deinitialized subsystem state.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnGameDataLoaded` | `FGameSaveDelegate` | Unbound | Public C++ multicast delegate | Broadcast after the load pipeline has applied the stored data to handlers successfully. It is not a `UPROPERTY`/Blueprint-assignable delegate. |
| `OnGameSaveStateChanged` | `FGameSaveState` | Unbound | `UPROPERTY(BlueprintAssignable)` | Dynamic multicast delegate broadcast when loading or saving changes `CurrentSaveState`; its parameter is `ESaveState SaveState`. |
| `SaveDataName` | `const FString` | `"GameSlot01"` | Private static member | Fixed slot name used by save, load, existence checks, and deletion. |
| `GameSaveDataFolder` | `const FString` | `"GameSaves"` | Private static member | Fixed folder prefix combined with the slot name for persistence operations. |
| `World` | `TWeakObjectPtr<UWorld>` | Unset/invalid | Private C++ member | World selected by the latest caller-based or explicit save/load request. It is weakly held. |
| `CurrentGameSaveData` | `TStrongObjectPtr<ULimenGameSaveData>` | Null | Private C++ member | Current in-memory payload. It is strongly held while active and returned as a const pointer by `GetCurrentGameSaveData()`. |
| `PreviousGameSaveData` | `TStrongObjectPtr<ULimenGameSaveData>` | Null | Private C++ member | Temporarily retains the previous payload so `DataSaved()` can restore it after a failed write. |
| `SaveSubsystem` | `TWeakObjectPtr<ULimenSaveSubsystem>` | Unset/invalid | Private C++ member | Reference to the persistence subsystem initialized as a subsystem dependency. |
| `bHasLoadedGameData` | `bool` | `false` | Private C++ member | Whether the subsystem has successfully applied a saved payload to the current world. |
| `bShouldLoadGameOnMapChange` | `bool` | `false` | Private C++ member | Pending flag consumed by `OnWorldActorsInitialized()` to initiate a load for the matching game instance's newly initialized world. |
| `bSaveInProgress` | `bool` | `false` | Private C++ member | Blocks overlapping save/load requests while asynchronous save work is pending. |
| `bIsDeinitialized` | `bool` | `false` initially | Private C++ member | Prevents starting/completing work after teardown; set true in `Deinitialize()` and reset in `Initialize()`. |
| `CurrentSaveState` | `ESaveState` | No explicit C++ member initializer | Private C++ member | Current operation state broadcast through `OnGameSaveStateChanged`. `ESaveState` is declared by the save-system dependency. |

## Functions

### `ULimenGameSaveSubsystem`
```cpp
ULimenGameSaveSubsystem();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets the current payload to null and initializes `bHasLoadedGameData` and `bShouldLoadGameOnMapChange` to false. The other in-class initialized flags retain their declared initial values.

### `Initialize`
```cpp
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `Collection` — Subsystem collection used to declare and initialize dependencies.
* **Returns:** Nothing.
* **Behavior:** Calls the parent initializer, clears the deinitialized flag, requires `ULimenSaveSubsystem` as a dependency, obtains it for this world, and checks that the pointer is non-null. It always registers world-actor-initialized and post-world-initialization delegates. It sets the pending map-load flag only when the settings option is enabled and this game instance is running in PIE. Finally it calls `LoadToCurrentSaveData()` to synchronously read the slot into the payload and broadcast loading state; this does not apply handler data to a world or set `bHasLoadedGameData` true.

### `Deinitialize`
```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Marks the subsystem deinitialized, clears the in-progress flag and previous-payload strong pointer, calls the parent implementation, and removes this object from the two world delegate lists. Asynchronous completion callbacks use a weak subsystem pointer and `DataSaved()` ignores completion after deinitialization.

### `SaveCurrentGame` — caller context
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Game Saves", meta=(WorldContext="Caller"))
void SaveCurrentGame(UObject* Caller);
```
* **Specifiers:** `BlueprintCallable`; `WorldContext="Caller"`.
* **Parameters:**
  * `Caller` — Object used by `GEngine->GetWorldFromContextObject` to identify a world; invalid context uses `EGetWorldErrorMode::Assert`.
* **Returns:** Nothing.
* **Behavior:** Stores the resolved world in `World` and forwards to the `UWorld*` overload. The overload may return without saving when teardown, another operation, an invalid persistence subsystem, or another persistence async operation is active.

### `LoadCurrentGame` — caller context
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Game Saves", meta=(WorldContext="Caller"))
void LoadCurrentGame(UObject* Caller);
```
* **Specifiers:** `BlueprintCallable`; `WorldContext="Caller"`.
* **Parameters:**
  * `Caller` — Object used by `GEngine->GetWorldFromContextObject` to identify a world; invalid context uses `EGetWorldErrorMode::Assert`.
* **Returns:** Nothing.
* **Behavior:** Stores the resolved world in `World` and forwards to the `UWorld*` overload, which applies the loaded payload and initializes its handler objects if a payload is available.

### `SaveCurrentGame` — explicit world
```cpp
void SaveCurrentGame(UWorld* InWorld);
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `InWorld` — World to associate with this request; if null, the subsystem's `GetWorld()` is used.
* **Returns:** Nothing.
* **Behavior:** Returns immediately if deinitialized, a game-save operation is active, the persistence subsystem is invalid, or the persistence subsystem already has an async operation. It selects and validates the requested world (falling back to the subsystem world), retains the old payload for rollback, creates a new payload, assigns its level index, and initializes configured saving handlers with the selected `World`. Handler setup failure is routed to `DataSaved(..., false)`; otherwise the payload is written asynchronously to `GameSaves/GameSlot01` for user index `0`.

### `LoadCurrentGame` — explicit world
```cpp
void LoadCurrentGame(UWorld* InWorld);
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `InWorld` — World to associate with this request; if null, the subsystem's `GetWorld()` is used.
* **Returns:** Nothing.
* **Behavior:** Uses the same deinitialization/overlap/persistence guards as the save overload, selects and validates the world, then synchronously reads the slot. If reading fails and no file exists, it starts a new save for that world and returns. If a file exists but cannot be read, it returns with `LoadingFailed` and no modal. If handler initialization fails, it broadcasts `LoadingFailed`, clears the loaded-data flag, and attempts to display the configured load-failure modal. If handlers initialize and apply successfully, it marks data loaded and broadcasts `OnGameDataLoaded`; it clears the pending map-load flag when the auto-load setting is disabled.

### `ScheduleGameLoadOnMapChange`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Game Saves", meta=(WorldContext="Caller"))
virtual void ScheduleGameLoadOnMapChange();
```
* **Specifiers:** `BlueprintCallable`; declared with `WorldContext="Caller"` metadata but has no caller parameter.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets `bShouldLoadGameOnMapChange`. The world-actor-initialized callback, registered during `Initialize` regardless of settings, consumes this flag for the next initialized world belonging to this game instance. It loads immediately if that world has begun play, otherwise waits for its `OnWorldBeginPlay` event.

### `HasLoadedGameData`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Game Saves")
bool HasLoadedGameData() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** The current `bHasLoadedGameData` flag.
* **Behavior:** Reads the flag; it does not trigger a load or verify that the current world still matches the world where data was applied.

### `DoesSavedDataExist`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Game Saves")
bool DoesSavedDataExist() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** The result of `UGameplayStatics::DoesSaveGameExist("GameSaves/GameSlot01", 0)`.
* **Behavior:** Checks only the fixed slot for user index zero; it does not attempt to load or validate the payload.

### `DeleteGameSave`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Game Saves")
void DeleteGameSave();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls `UGameplayStatics::DeleteGameInSlot` for `GameSaves/GameSlot01`, user index zero. It does not update the in-memory payload or broadcast a state change.

### `ShouldSaveData`
```cpp
virtual bool ShouldSaveData() const override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `true`.
* **Behavior:** Always opts this subsystem into save-interface processing.

### `ShouldLoadData`
```cpp
virtual bool ShouldLoadData() const override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `true`.
* **Behavior:** Always opts this subsystem into load-interface processing.

### `PreDataSaved`
```cpp
virtual void PreDataSaved() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty save-interface callback.

### `PostDataSaved`
```cpp
virtual void PostDataSaved() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty save-interface callback.

### `PreDataLoaded`
```cpp
virtual void PreDataLoaded() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty load-interface callback.

### `PostDataLoaded`
```cpp
virtual void PostDataLoaded() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty load-interface callback. The save/load orchestration is performed by this subsystem's explicit methods instead.

### `GetUniqueDeterministicId`
```cpp
virtual FName GetUniqueDeterministicId() const override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** The FName of this object's class (`GetClass()->GetFName()`).
* **Behavior:** Uses the class name as the save-object deterministic identifier.

### `GetCurrentGameSaveData`
```cpp
UFUNCTION(BlueprintCallable)
const ULimenGameSaveData* GetCurrentGameSaveData() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** The currently held payload, or `nullptr` when the strong pointer is empty.
* **Behavior:** Exposes the current payload as const; it does not copy or load it.

### `IsGameLoadScheduled`
```cpp
UFUNCTION(BlueprintCallable)
bool IsGameLoadScheduled() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** The `bShouldLoadGameOnMapChange` flag.
* **Behavior:** Reports whether a map-change load is pending; it does not verify that the world callback was registered.

### `DataSaved`
```cpp
void DataSaved(const FString& SaveName, const int32 UserIndex, const bool bSuccess);
```
* **Specifiers:** Protected C++ callback.
* **Parameters:**
  * `SaveName` — Slot identifier supplied by the persistence completion callback; not otherwise used.
  * `UserIndex` — User index supplied by the persistence completion callback; not otherwise used.
  * `bSuccess` — Whether persistence completed successfully.
* **Returns:** Nothing.
* **Behavior:** Ignores completion after deinitialization. On failure while a save is in progress, restores the previous payload. It then clears the rollback payload and in-progress flag, sets and broadcasts `SavingComplete` or `SavingFailed`, and displays the save-error modal on failure.

### `SaveToCurrentSaveData`
```cpp
void SaveToCurrentSaveData();
```
* **Specifiers:** Private C++ helper.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets and broadcasts `Saving`, then requests an asynchronous write of `CurrentGameSaveData` to the fixed slot. Its completion lambda holds a weak subsystem pointer and calls `DataSaved()` only while that object remains valid. If the persistence subsystem rejects the request immediately, it routes the failure through `DataSaved()`.

### `LoadToCurrentSaveData`
```cpp
void LoadToCurrentSaveData();
```
* **Specifiers:** Private C++ helper.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Broadcasts `Loading`, synchronously requests the fixed slot as `ULimenGameSaveData`, stores a non-null result as the current payload (or marks loaded-data false when no object is returned), then broadcasts `LoadingComplete` or `LoadingFailed`. It reads the payload only; it does not initialize handlers or mark the world as loaded.

### `InitializeHandlersForSaving`
```cpp
bool InitializeHandlersForSaving();
```
* **Specifiers:** Private C++ helper.
* **Parameters:** None.
* **Returns:** `false` if a configured non-null handler class cannot be loaded, is abstract, or cannot accept the selected world; otherwise `true`.
* **Behavior:** Reads configured soft classes, skips null entries, synchronously resolves each class, creates a temporary handler with this subsystem as its outer, and calls `SaveDataFrom(World.Get())`. For each valid handler it constructs an `FObjectSaveData` record and marks the temporary handler for destruction. On success it replaces `CurrentGameSaveData->StoredSaveHandlers` with the collected records.

### `InitializeHandlersForLoading`
```cpp
bool InitializeHandlersForLoading();
```
* **Specifiers:** Private C++ helper.
* **Parameters:** None.
* **Returns:** `false` if a record lacks a class, its handler class cannot be resolved or is abstract, record data cannot be applied, or the handler rejects the selected world; otherwise `true`.
* **Behavior:** Iterates the current payload's handler records, creates a temporary instance for each resolved concrete handler class, applies the record with `FObjectSaveData::LoadData`, and calls `LoadDataTo(World.Get())`. It marks each temporary object for destruction after processing. It stops on the first invalid record or failed handler, without undoing effects of earlier handlers.

### `OnWorldActorsInitialized`
```cpp
void OnWorldActorsInitialized(const FActorsInitializedParams& InitializationParams);
```
* **Specifiers:** Private C++ world-delegate callback.
* **Parameters:** `InitializationParams` — Actor-initialization information for the world that became ready.
* **Returns:** Nothing.
* **Behavior:** If a map load is pending and the world belongs to this game instance, consumes the flag. It calls `LoadCurrentGame()` immediately when play has begun; otherwise it adds a weak callback to that world's `OnWorldBeginPlay` event and loads then if the subsystem and pending world remain valid.

### `FailedToLoadDataModalDismissed`
```cpp
void FailedToLoadDataModalDismissed(ULimenGenericModalWidget* ModalWidget, bool bAccepted);
```
* **Specifiers:** Private `UFUNCTION` modal callback.
* **Parameters:** `ModalWidget` — Modal whose response delegate is being handled; `bAccepted` — response value, unused by this implementation.
* **Returns:** Nothing.
* **Behavior:** Removes this subsystem's response binding from the modal and opens the main menu through `ULimenLevelManagerSubsystem`. It checks that the level manager exists; it does not branch on whether the response was accepted.

### `FailedToSaveDataModalDismissed`
```cpp
void FailedToSaveDataModalDismissed(ULimenGenericModalWidget* ModalWidget, bool bAccepted);
```
* **Specifiers:** Private `UFUNCTION` modal callback.
* **Parameters:** `ModalWidget` — Modal whose response delegate is being handled; `bAccepted` — response value, unused by this implementation.
* **Returns:** Nothing.
* **Behavior:** Removes this subsystem's response binding from the modal. It performs no additional action.

### `DisplaySaveErrorModal`
```cpp
void DisplaySaveErrorModal();
```
* **Specifiers:** Private C++ helper.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Returns without displaying anything if there is no game instance or modal subsystem. Otherwise it requests a confirmation modal using `SaveGameFailedModalParams` and, if a modal is returned, binds `FailedToSaveDataModalDismissed` to its response delegate.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnGameDataLoaded` (`FGameSaveDelegate`) | `void()` | After a loaded payload's handler records have been applied and the subsystem marks `bHasLoadedGameData` true. It is not broadcast for a failed load or a load with no save data. |
| `OnGameSaveStateChanged` (`FGameSaveState`) | `void(ESaveState SaveState)` | Broadcast when the implementation sets an operation state: `Loading` followed by the slot read's `LoadingComplete` or `LoadingFailed`; `Saving` followed by `SavingComplete` or `SavingFailed`. If handler initialization fails after a successful slot read, it additionally broadcasts `LoadingFailed`. A missing slot may be followed by a new save attempt. |

## Lifecycle & Usage Notes

`Initialize()` requires `ULimenSaveSubsystem`, registers global world delegates, and reads the current slot immediately. That initial read only fills the in-memory payload; applying handler state to a world requires `LoadCurrentGame()`. `Deinitialize()` removes the delegates, clears the in-progress marker and rollback payload, and protects against late asynchronous save completion. The fixed persistence slot is `GameSaves/GameSlot01`, user index zero.

From an actor method, acquire the game-instance subsystem and pass the actor as the world context:

```cpp
#include "Engine/GameInstance.h"
#include "Subsystems/LimenGameSaveSubsystem.h"

if (UGameInstance* Instance = GetGameInstance())
{
    if (ULimenGameSaveSubsystem* Saves = Instance->GetSubsystem<ULimenGameSaveSubsystem>())
    {
        Saves->SaveCurrentGame(this);
    }
}
```

For a map-change load, call `ScheduleGameLoadOnMapChange()`. When the matching game instance's world actors initialize, the callback clears the scheduled flag and loads immediately if the world has begun play, otherwise it attaches a weak callback to `OnWorldBeginPlay`. The delegates are registered regardless of settings. `bAutoLoadGameOnBeginPlay` only initializes the pending flag for a PIE game instance; it does not trigger an automatic standalone or packaged-game load. The post-world-initialization callback resets `bHasLoadedGameData` for worlds belonging to this game instance.

Configured handler setup takes place in temporary objects and passes the selected `World` member to each handler. `LoadToCurrentSaveData()` performs the underlying load synchronously; only the save write is asynchronous. A missing slot on a requested load causes a new save to be started; an existing but unreadable save only broadcasts `LoadingFailed` and does not display the load modal. When a load fails, the code sets `bHasLoadedGameData` false but does not clear an already-held `CurrentGameSaveData` payload. Handler restoration is not transactional: if a handler fails, effects from earlier handlers remain applied.

`FailedToLoadDataModalDismissed()` removes the modal callback and opens the main menu through the level manager; its `bAccepted` argument is not used. Save-modal dismissal only unregisters the callback. Modal display can silently be skipped when the relevant game instance/modal subsystem is unavailable. Deleting the slot does not clear the held payload or state.

## Related
* [Game Save Subsystem](limen-game-saves-system-save-subsystem.md)
* [Quick Start: Game Save Subsystem](limen-game-saves-quickstart-save-subsystem.md)
* [`ULimenGameSaveData`](limen-game-saves-api-ulimen-game-save-data.md)
* [`ULimenGameSavesDeveloperSettings`](limen-game-saves-api-ulimen-game-saves-developer-settings.md)
* [`ULimenSavesHandler`](limen-game-saves-api-ulimen-saves-handler.md)