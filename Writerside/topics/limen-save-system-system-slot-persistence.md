# Slot Persistence

 | |
 :--- | :--- |
 **Module** | `LimenSaveSystem` |
 **Entry Point** | `ULimenSaveSubsystem` (`UGameInstanceSubsystem`) |
 **Dependencies** | `Engine` (`UGameplayStatics`), `UMG` and `LimenWidgets` (save indicator) |

## Overview & Problem Solved

`ULimenSaveSubsystem` is the single place to write and read a `ULimenSaveData` slot. On top of `UGameplayStatics` it adds input validation, a guard against overlapping asynchronous operations, a state delegate for UI, and the optional [save indicator](limen-save-system-system-save-indicator.md). Because it is a game instance subsystem, it lasts across level changes.

It accepts only `ULimenSaveData` and its subclasses, and always uses user index `0`. Use `UGameplayStatics` directly if you need another `USaveGame` base class, several user indices, or slot deletion.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenSaveSubsystem`](limen-save-system-api-ulimen-save-subsystem.md) | Saves and loads slots, tracks the asynchronous operation, and drives the indicator. |
 [`ULimenSaveData`](limen-save-system-api-ulimen-save-data.md) | The save object written to and read from a slot. |
 [`ESaveState`](limen-save-system-api-e-save-state.md) | Values broadcast through `OnSaveStateChanged`. |
 [`ULimenSaveWidget`](limen-save-system-api-ulimen-save-widget.md) | Optional indicator owned by the subsystem. |

### Operations

 Function | Slot name | Asynchronous | Updates state and delegate | Blueprint |
 :--- | :--- | :--- | :--- | :--- |
 `SaveData(SaveData, DataName)` | `FString` | No | No | Callable |
 `SaveData<T>(DataName)` | `FString` | No | No | C++ only |
 `SaveDataAsync(SaveData, DataName, Callback)` | `FString` | Yes | Yes | C++ only |
 `SaveDataAsync<T>(DataName, Callback)` | `FString` | Yes | Yes | C++ only |
 `LoadData(DataName)` | `FString` | No | No | Callable |
 `LoadData<T>(DataName)` | `FString` | No | No | C++ only |
 `LoadDataAsync(DataName, Callback)` | `FName` | Yes | Yes | C++ only |

`SaveData<T>(DataName)` and `SaveDataAsync<T>(DataName, Callback)` save a **newly constructed** `T` with its default values. They do not capture anything from the game, and they overwrite whatever the slot held.

### States

 `ESaveState` | Broadcast when |
 :--- | :--- |
 `Undefined` | Never broadcast. |
 `Saving` | An asynchronous save starts. |
 `SavingComplete` | An asynchronous save reports success. |
 `SavingFailed` | An asynchronous save reports failure. |
 `Loading` | An asynchronous load starts. |
 `LoadingComplete` | An asynchronous load returns a `ULimenSaveData`. |
 `LoadingFailed` | An asynchronous load returns nothing, or an object of another class. |

The subsystem stores no current state. Listeners receive it only through the delegate, and `IsAsyncOperationInProgress()` tells you only whether something is running.

## Lifecycle & Data Flow

### Initialization

`Initialize` clears the deinitialized flag and, if **Save Widget Class** is configured, creates the indicator widget. A widget that cannot be created is logged and skipped. The subsystem has no `ShouldCreateSubsystem` override, so every game instance gets one.

`ULimenSaveSubsystem::Get(World)` returns it. The result is `nullptr` if the world is null or has no game instance, so check it before use. `Get` is C++ only.

### Synchronous save and load

- `SaveData` returns `false` for a null object or empty name. Otherwise it returns the result of `SaveGameToSlot`.
- `LoadData` returns `nullptr` if the slot does not exist, cannot be loaded, or does not contain a `ULimenSaveData`.

Neither checks whether an asynchronous operation is running.

### Asynchronous save

1. `SaveDataAsync` returns `false`, without calling your callback, if the object is null, the name is empty, another asynchronous operation is running, or the subsystem is deinitialized.
2. It binds a weak lambda that holds a copy of your callback.
3. It marks the operation as running, shows the indicator and calls its `SaveStarted` event, then broadcasts `Saving`.
4. It calls `UGameplayStatics::AsyncSaveGameToSlot` and returns `true`. The engine serializes the object before that call returns and writes the bytes in the background.
5. On completion it clears the running flag, calls `SaveFinished` and hides the indicator, broadcasts `SavingComplete` or `SavingFailed`, and then calls your callback.

### Asynchronous load

1. `LoadDataAsync` returns `false` if the name is `NAME_None`, another asynchronous operation is running, or the subsystem is deinitialized.
2. It marks the operation as running, broadcasts `Loading`, and calls `AsyncLoadGameFromSlot`.
3. On completion it casts the result to `ULimenSaveData`, clears the running flag, broadcasts `LoadingComplete` or `LoadingFailed`, and calls your callback with the data or `nullptr`.

The indicator is not shown during loading. The running flag is cleared before the broadcast and callback, so either one may start the next operation.

### Teardown

`Deinitialize` sets the deinitialized flag, clears the running and indicator flags, unbinds and removes the widget, and releases it. An operation still in flight produces no broadcast and no callback afterwards.

## Decoupling & Extension Points

- **`OnSaveStateChanged`** (`BlueprintAssignable`) lets UI and gameplay follow asynchronous operations without knowing who started them.
- **Save data subclasses** add fields. Every non-transient `UPROPERTY` is written by the engine's save serialization.
- **Indicator class** is chosen through configuration, not code.

The subsystem has no virtual save or load functions and no storage interface. Deriving from it is not a way to customize it: the engine would create the derived subsystem in addition to the base one. Wrap it in your own class instead.

## Limitations & Edge Cases

- **One asynchronous operation at a time.** Further requests are rejected, not queued. Always check the return value.
- **Synchronous calls bypass the guard** and can touch a slot while an asynchronous operation is using it. They also broadcast nothing.
- **Loaded objects are not kept alive.** The asynchronous load holds a strong pointer only for the duration of the callback. Store the result of either load in a `UPROPERTY`.
- **Failure detail.** A missing slot, an unreadable file, and a wrong class are all reported as `nullptr`.
- **`FName` slot names.** `LoadDataAsync` converts an `FName` to a string. `FName` ignores case and may not preserve your casing outside the editor, which matters on case-sensitive file systems.
- **Callback captures.** The weak lambda protects the subsystem, not objects captured by your callback. Capture them weakly.
- **Threading.** Call these functions on the game thread.

## Related

* [Quick Start: Slot Persistence](limen-save-system-quickstart-slot-persistence.md)
* [Save Indicator](limen-save-system-system-save-indicator.md)
* [Module Overview](limen-save-system-overview.md)
