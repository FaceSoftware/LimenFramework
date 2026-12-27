# ULimenGameSavesDeveloperSettings

 | |
 :--- | :--- |
 **Module** | `LimenGameSaves` |
 **Header** | `#include "Developer/LimenGameSavesDeveloperSettings.h"` |
 **Inherits** | `UDeveloperSettings` |
 **Reflection** | `UCLASS(Config="Limen")` |

## Purpose & Role

`ULimenGameSavesDeveloperSettings` is the project-level configuration point consumed by the game-save subsystem. It supplies soft class references for save handlers, modal parameters used after save failure or handler initialization failure during load, and a testing option for scheduling a load at the start of a Play-In-Editor session. Configure the handler list here; the subsystem resolves the classes when it collects or restores a payload.

The settings section is registered in the Project settings under the Game category with the section name `Limen - Game Saves`. In editor builds it also supplies the displayed section title and description. The class uses the `Limen` config name; it does not load or instantiate handlers itself.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `SaveHandlers` | `TArray<TSoftClassPtr<ULimenSavesHandler>>` | Empty array | `EditAnywhere, Config` | Soft references to handler classes instantiated to gather save data and apply saved records. Null references are skipped by the subsystem. A resolved class that is missing or abstract makes handler initialization fail. |
| `LoadGameFailedModalParams` | `FModalParams` | Title `Save Data Corrupted`; message `Something went wrong loading the save data.` | `EditAnywhere, Config` | Parameters passed to the modal displayed when handler initialization for a load fails. A save file that exists but cannot be loaded reaches `LoadingFailed` without showing this modal in the current implementation. |
| `SaveGameFailedModalParams` | `FModalParams` | Title `Save Error`; message `Something went wrong saving game data.` | `EditAnywhere, Config` | Parameters passed to the confirmation modal displayed after a save operation fails, when a game instance and modal subsystem are available. |
| `bAutoLoadGameOnBeginPlay` | `bool` | `false` | `EditAnywhere, Config` | At subsystem initialization, when true in a PIE world, sets the pending map-load flag so the first matching initialized world is loaded. It does not itself load the game or call `ScheduleGameLoadOnMapChange()`. The subsystem's world delegates are registered regardless of this setting. |

## Functions

### `GetContainerName`
```cpp
virtual FName GetContainerName() const override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `"Project"`.
* **Behavior:** Selects the Project Settings container for this settings section.

### `GetCategoryName`
```cpp
virtual FName GetCategoryName() const override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `"Game"`.
* **Behavior:** Places the settings section in the Game category.

### `GetSectionName`
```cpp
virtual FName GetSectionName() const override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `"Limen - Game Saves"`.
* **Behavior:** Supplies the section identifier used to register the settings page.

### `GetSectionText`
```cpp
virtual FText GetSectionText() const override;
```
* **Specifiers:** `C++ only`; compiled only with `WITH_EDITOR`.
* **Parameters:** None.
* **Returns:** An `FText` created from the name `Limen - Game Saves`.
* **Behavior:** Supplies the visible editor section title.

### `GetSectionDescription`
```cpp
virtual FText GetSectionDescription() const override;
```
* **Specifiers:** `C++ only`; compiled only with `WITH_EDITOR`.
* **Parameters:** None.
* **Returns:** An `FText` created from `Settings for the game save system`.
* **Behavior:** Supplies the editor section description.

## Lifecycle & Usage Notes

The subsystem reads the class default object for these settings, so configuration is project-wide rather than stored per subsystem instance. `SaveHandlers` uses soft class references, but saving resolves them with `LoadSynchronous()`; avoid assuming the class is already resident. In PIE, the auto-load setting initializes a pending load flag. Outside that path, call `ScheduleGameLoadOnMapChange()` to request a deferred load; the subsystem's actor-initialization listeners are registered in either case.

## Related
* [Game Save Subsystem](limen-game-saves-system-save-subsystem.md)
* [Quick Start: Game Save Subsystem](limen-game-saves-quickstart-save-subsystem.md)
* [`ULimenGameSaveSubsystem`](limen-game-saves-api-ulimen-game-save-subsystem.md)