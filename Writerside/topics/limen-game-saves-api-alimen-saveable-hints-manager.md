# ALimenSaveableHintsManager

 | |
 :--- | :--- |
 **Module** | `LimenGameSaves` |
 **Header** | `#include "GameplayManagers/LimenSaveableHintsManager.h"` |
 **Inherits** | `ALimenHintsManager`, `ILimenSaveObjectInterface` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenSaveableHintsManager` extends the hints manager actor with `ILimenSaveObjectInterface` support. Its `SavedHintClasses` property stores soft class paths for the configured hint classes so the save-object serialization can persist them. Use it when the set of available hints should be restored by the game-save handler pipeline; this class does not implement its own disk I/O.

At `BeginPlay`, if the game-save subsystem reports no loaded game data, the manager snapshots its inherited hint-class list and calls `InitializeHints()`, then registers a dismissal callback for each current hint. After saved data is restored, `PostDataLoaded()` resolves the saved paths, replaces the inherited hint-class list with the classes that resolved successfully, initializes them, and registers dismissal callbacks. Hint creation and runtime management remain the inherited manager's responsibility.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `SavedHintClasses` | `TArray<FSoftClassPath>` | Empty array | `UPROPERTY(SaveGame)`; private | Class paths persisted for the hints kept by this manager. Saving rebuilds the array from `HintClasses`; loading resolves each path and rebuilds the inherited class list. |

## Functions

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the parent implementation, obtains `ULimenGameSaveSubsystem` from the world's game instance, and if `HasLoadedGameData()` is false, calls `SaveHints()` followed by `SetupRemoveStaleHints()`. The subsystem pointer is dereferenced without a null check.

### `ShouldSaveData`
```cpp
virtual bool ShouldSaveData() const override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `true`.
* **Behavior:** Always allows this actor's save data to participate.

### `ShouldLoadData`
```cpp
virtual bool ShouldLoadData() const override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `true`.
* **Behavior:** Always allows this actor's save data to be restored.

### `PreDataSaved`
```cpp
virtual void PreDataSaved() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty save-interface callback; it does not refresh `SavedHintClasses` itself.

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
* **Behavior:** Calls `LoadSavedHints()` to resolve and initialize saved classes, then calls `SetupRemoveStaleHints()` to register dismissal cleanup.

### `GetUniqueDeterministicId`
```cpp
virtual FName GetUniqueDeterministicId() const override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `NAME_None`.
* **Behavior:** Does not provide a non-empty deterministic identifier in this implementation.

### `LoadSavedHints`
```cpp
void LoadSavedHints();
```
* **Specifiers:** Private C++ helper.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Clears inherited `HintClasses`, tries to resolve each saved path as a `ULimenHint` class, logs a warning and skips paths that fail to load, and adds a soft class pointer for each resolved class. It then calls `InitializeHints()`. Dismissal callbacks are registered separately by `SetupRemoveStaleHints()`.

### `SaveHints`
```cpp
void SaveHints();
```
* **Specifiers:** Private C++ helper.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Clears `SavedHintClasses`, checks each inherited hint class for null, synchronously loads it to form an `FSoftClassPath`, appends the path, and calls `InitializeHints()`.

### `SetupRemoveStaleHints`
```cpp
void SetupRemoveStaleHints();
```
* **Specifiers:** Private C++ helper.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Adds an `OnHintDismissed` weak lambda for every current hint. Each lambda captures the dismissed hint's class path and removes it from `SavedHintClasses`. The callback is bound to this manager and does not capture or retain the hint object.

## Lifecycle & Usage Notes

The actor's save/load callbacks are invoked by the save-object pipeline. On the no-loaded-data path, `BeginPlay()` records the configured class paths and initializes hints. On restore, `PostDataLoaded()` loads the saved classes and initializes hints before registering dismissal cleanup. Missing classes are warned about and skipped; no placeholder is added for them. `BeginPlay()` assumes that the world, game instance, and game-save subsystem are available, because it dereferences the subsystem lookup without a null check. `GetUniqueDeterministicId()` returns `NAME_None`, so this implementation does not supply a non-empty deterministic identifier.

## Related
* [Saveable Hints](limen-game-saves-system-saveable-hints.md)
* [Quick Start: Saveable Hints](limen-game-saves-quickstart-saveable-hints.md)
* [`ULimenGameSaveSubsystem`](limen-game-saves-api-ulimen-game-save-subsystem.md)