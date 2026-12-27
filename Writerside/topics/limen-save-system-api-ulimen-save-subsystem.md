# ULimenSaveSubsystem

 | |
 :--- | :--- |
 **Module** | `LimenSaveSystem` |
 **Header** | `#include "Subsystems/LimenSaveSubsystem.h"` |
 **Inherits** | `UGameInstanceSubsystem` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenSaveSubsystem` is the game-instance-owned entry point for writing and reading `ULimenSaveData` through Unreal's save-slot functions. It offers synchronous and asynchronous slot operations, uses user index `0`, prevents overlapping asynchronous operations on the same subsystem, and broadcasts asynchronous state changes. It does not collect actors or objects, apply loaded records, or create actors; the calling game code builds and consumes the `ULimenSaveData`.

When a `ULimenSaveWidget` class is configured, the subsystem creates and retains one widget during initialization and uses it to indicate asynchronous saves. Its widget presentation calls occur for asynchronous saves, not for asynchronous loads or synchronous slot operations.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnSaveStateChanged` | `FAsyncSaveStateChanged` | Empty multicast delegate | `BlueprintAssignable` | Broadcasts asynchronous save/load state transitions. The event argument is an `ESaveState`; no current-state property is exposed. |

Private implementation state is not exposed as API properties: the subsystem tracks whether one async operation is active or it has deinitialized, and retains the optional widget with a `TStrongObjectPtr`.

## Functions

### `ULimenSaveSubsystem`
```cpp
ULimenSaveSubsystem();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** A subsystem instance.
* **Behavior:** Initializes the internal save-widget visibility flag to false.

### `Initialize`
```cpp
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
```
* **Specifiers:** C++ only; `UGameInstanceSubsystem` override.
* **Parameters:** `Collection` — subsystem collection passed by Unreal.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass, clears the deinitialized flag, and reads `ULimenSaveSystemDeveloperSettings`. If `SaveWidgetClass` is set, creates a widget named `SaveWidget`, holds it strongly, and binds its animation-finished delegate to the subsystem's visibility handler.

### `Deinitialize`
```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** C++ only; `UGameInstanceSubsystem` override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Marks the subsystem deinitialized, clears the active-operation and widget-visibility flags, calls the superclass, then removes the widget delegate binding, hides/removes the widget, and resets its strong pointer if valid. Async lambdas check the deinitialized flag and do not deliver later completion callbacks after teardown.

### `Get`
```cpp
static ULimenSaveSubsystem* Get(const UWorld* World);
```
* **Specifiers:** C++ only; static.
* **Parameters:** `World` — world associated with a game instance; may be null.
* **Returns:** The world's `ULimenSaveSubsystem`, or `nullptr` if `World` is null or has no game instance.
* **Behavior:** Returns `nullptr` immediately for a null world. Otherwise retrieves the game's subsystem if a game instance exists; it does not assert that a subsystem was found.

### `SaveData`
```cpp
bool SaveData(ULimenSaveData* SaveData, const FString& DataName);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Save System")`.
* **Parameters:** `SaveData` — save object to write; `DataName` — non-empty slot name.
* **Returns:** `false` for a null save object or empty name; otherwise returns the result of `UGameplayStatics::SaveGameToSlot`.
* **Behavior:** Saves synchronously to the named slot with user index `0`. It does not broadcast `OnSaveStateChanged` or check the asynchronous-operation flag.

### `SaveData<T>`
```cpp
template<typename T>
bool SaveData(const FString& DataName);
```
* **Specifiers:** C++ only; template. Compile-time assertion requires `T` to derive from `ULimenSaveData`.
* **Parameters:** `DataName` — slot name passed to the non-template overload.
* **Returns:** The result of `SaveData(NewObject<T>(), DataName)`.
* **Behavior:** Constructs a `T` with `NewObject<T>()` and immediately delegates to synchronous save. This overload provides no opportunity for the caller to populate the new object first; use the object-taking overload when saving prepared data.

### `SaveDataAsync`
```cpp
bool SaveDataAsync(
    ULimenSaveData* SaveData,
    const FString& DataName,
    const TFunction<void(const FString&, const int32, const bool)>& SaveFinishCallback);
```
* **Specifiers:** C++ only.
* **Parameters:** `SaveData` — save object to write; `DataName` — non-empty slot name; `SaveFinishCallback` — optional function receiving completed slot name, user index, and success flag.
* **Returns:** `false` if the object is null, name is empty, another async operation is active, or the subsystem is deinitialized; otherwise `true` after it submits the request.
* **Behavior:** Copies the callback into a weak subsystem-bound async delegate, marks the save started (including widget/state notification), and calls `AsyncSaveGameToSlot` with user index `0`. On completion while the subsystem is alive, it calls `AsyncSaveFinished` first, then invokes a non-empty callback with the engine-provided name/index/result. `true` means the request was submitted, not that saving succeeded.

### `SaveDataAsync<T>`
```cpp
template<typename T>
bool SaveDataAsync(
    const FString& DataName,
    const TFunction<void(const FString&, const int32, const bool)>& SaveFinishCallback);
```
* **Specifiers:** C++ only; template. Compile-time assertion requires `T` to derive from `ULimenSaveData`.
* **Parameters:** `DataName` — slot name; `SaveFinishCallback` — completion callback.
* **Returns:** The result of the non-template `SaveDataAsync` overload.
* **Behavior:** Creates `T` with `NewObject<T>()` and immediately forwards it with the slot name and callback. This overload provides no opportunity for the caller to populate the new object first; use the object-taking overload when saving prepared data.

### `LoadData`
```cpp
ULimenSaveData* LoadData(const FString& DataName);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Save System")`.
* **Parameters:** `DataName` — slot name to read.
* **Returns:** Loaded `ULimenSaveData`, or `nullptr` if the slot does not exist or the loaded `USaveGame` cannot be cast to `ULimenSaveData`.
* **Behavior:** Checks slot existence using user index `0`, loads synchronously, then casts the result. It does not broadcast state changes or check whether an async operation is active.

### `LoadData<SaveDataClass>`
```cpp
template<typename SaveDataClass>
SaveDataClass* LoadData(const FString& DataName);
```
* **Specifiers:** C++ only; template. Compile-time assertion requires `SaveDataClass` to derive from `ULimenSaveData`.
* **Parameters:** `DataName` — slot name passed to the base overload.
* **Returns:** The loaded save object cast to `SaveDataClass`, or `nullptr` if loading fails or the class does not match.
* **Behavior:** Calls the non-template `LoadData` and casts its result to the requested derived class.

### `LoadDataAsync`
```cpp
bool LoadDataAsync(
    const FName& DataName,
    const TFunction<void(const FString&, const int32, ULimenSaveData*)>& LoadFinishCallback);
```
* **Specifiers:** C++ only.
* **Parameters:** `DataName` — non-`None` slot name; `LoadFinishCallback` — optional callback receiving the engine slot name, user index, and loaded data (or null).
* **Returns:** `false` for `NAME_None`, an active async operation, or a deinitialized subsystem; otherwise `true` after submitting the request.
* **Behavior:** Copies the callback into a weak subsystem-bound delegate, marks the operation active, broadcasts `Loading`, and calls `AsyncLoadGameFromSlot` for user index `0`. On completion while alive, it casts the result to `ULimenSaveData`, temporarily holds the result strongly through the callback, clears the active flag, broadcasts `LoadingComplete` for a valid cast or `LoadingFailed` otherwise, and then calls a non-empty callback. The callback's object pointer is not retained by the subsystem after that callback returns.

### `IsAsyncOperationInProgress`
```cpp
bool IsAsyncOperationInProgress() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Whether the subsystem's single async-operation flag is set.
* **Behavior:** Returns the flag used to reject overlapping async save/load requests. Synchronous operations do not set it.

### `AsyncSaveStarted` (protected)
```cpp
void AsyncSaveStarted(const FString& StringDataName, const int32 UserIndex);
```
* **Specifiers:** C++ only; protected.
* **Parameters:** Slot name and user index; the current implementation does not use either parameter.
* **Returns:** Nothing.
* **Behavior:** Marks an async operation active. If the widget is valid, shows it, invokes `SaveStarted`, and marks it as desired visible; then broadcasts `Saving`.

### `AsyncSaveFinished` (protected)
```cpp
void AsyncSaveFinished(const FString& StringDataName, const int32 UserIndex, const bool bSuccess);
```
* **Specifiers:** C++ only; protected.
* **Parameters:** Completion slot name and user index (unused by the current implementation), and whether saving succeeded.
* **Returns:** Nothing.
* **Behavior:** Clears the active-operation flag, calls `SaveFinished` and hides the widget if valid, clears the desired-visible flag, then broadcasts `SavingComplete` or `SavingFailed` according to `bSuccess`.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnSaveStateChanged` | `FAsyncSaveStateChanged(const ESaveState CurrentSaveState)` | For async saves, broadcasts `Saving` before the engine request and `SavingComplete`/`SavingFailed` on completion. For async loads, broadcasts `Loading` before the request and `LoadingComplete`/`LoadingFailed` on completion. It is not broadcast by synchronous slot calls; teardown suppresses late async completion broadcasts. |

## Lifecycle & Usage Notes

Unreal creates this `UGameInstanceSubsystem` and calls `Initialize`/`Deinitialize`. `Get(World)` accepts a null world and returns null for a null world or a world without a game instance. Only one async save or load can be active per subsystem; sync methods are not blocked by that flag. Async completion handlers are weakly bound to the subsystem and suppressed after deinitialization. The private animation-finished handler reconciles widget visibility with the current desired-visible flag, preventing an animation callback from leaving the widget in the wrong visibility state.

## Related
* [Slot Persistence](limen-save-system-system-slot-persistence.md)
* [Quick Start](limen-save-system-quickstart-slot-persistence.md)
* [`ESaveState` API Reference](limen-save-system-api-e-save-state.md)
* [`ULimenSaveData` API Reference](limen-save-system-api-ulimen-save-data.md)
* [`ULimenSaveWidget` API Reference](limen-save-system-api-ulimen-save-widget.md)