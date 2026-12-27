# Saveable Hints

| | |
| :--- | :--- |
| **Module** | `LimenGameSaves` |
| **Entry Point** | `ALimenSaveableHintsManager` (actor placed in a level) |
| **Dependencies** | `LimenHints`, `LimenSaveSystem`, `LimenCore` (logging), `Engine` |

## Overview & Problem Solved

`ALimenSaveableHintsManager` adds persistence to `ALimenHintsManager` from [LimenHints](limen-hints-overview.md). It keeps a list of the hint classes that have not been dismissed, marks it `SaveGame`, and rebuilds the manager's hints from that list after its data is loaded.

Use it in place of `ALimenHintsManager` when dismissed hints must stay dismissed. The actor does not save itself: a [save handler](limen-game-saves-system-save-handlers.md) in your project must capture and restore it.

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ALimenSaveableHintsManager`](limen-game-saves-api-alimen-saveable-hints-manager.md) | Derives from `ALimenHintsManager` and implements `ILimenSaveObjectInterface`. |
| `ALimenHintsManager` | External. Provides `HintClasses`, `Hints`, and `InitializeHints()`. |
| `ULimenHint` | External. A hint object with an `OnHintDismissed` delegate. |
| [`ULimenGameSaveSubsystem`](limen-game-saves-api-ulimen-game-save-subsystem.md) | Queried in `BeginPlay` through `HasLoadedGameData()`. |

<!-- TODO: verify ALimenHintsManager's BeginPlay and InitializeHints behavior, including whether InitializeHints replaces or appends to Hints, and the editability of HintClasses in LimenHints -->

### Members

| Member | Behavior |
| :--- | :--- |
| `TArray<FSoftClassPath> SavedHintClasses` | Private, `UPROPERTY(SaveGame)`. Class paths of the remaining hints. |
| `BeginPlay()` | Calls `Super`, then captures the list if no game data has been loaded. |
| `ShouldSaveData()`, `ShouldLoadData()` | Return `true`. |
| `PreDataSaved()`, `PostDataSaved()`, `PreDataLoaded()` | Empty. |
| `PostDataLoaded()` | Rebuilds the hints from `SavedHintClasses`. |
| `GetUniqueDeterministicId()` | Returns `NAME_None`. |
| `LoadSavedHints()`, `SaveHints()`, `SetupRemoveStaleHints()` | Private helpers, described below. |

The class adds no delegates and no Blueprint functions.

## Lifecycle & Data Flow

### 1. Initialization

`BeginPlay` asks the game save subsystem whether data has been loaded. When `HasLoadedGameData()` is `false`:

1. `SaveHints` empties `SavedHintClasses`, loads every class in `HintClasses` synchronously, records its path, and calls `InitializeHints()`. Despite its name, it writes nothing to disk.
2. `SetupRemoveStaleHints` binds a weak lambda to each hint's `OnHintDismissed`.

When `HasLoadedGameData()` is `true`, the class does neither step.

### 2. Runtime Execution

#### Dismissal

When a bound hint is dismissed, its class path is removed from `SavedHintClasses`. All entries with that path are removed. `HintClasses` is not changed.

#### Save

Your handler captures the actor, for example with `FActorSaveData`. The list as it stands is persisted. A dismissal becomes permanent only after a successful save.

#### Load

1. Your handler applies the record, and `PostDataLoaded` runs.
2. `LoadSavedHints` empties `HintClasses` and loads each saved path with `TryLoadClass<ULimenHint>()`. A class that cannot be loaded is logged as a warning (`Failed to load saved hint class`) and skipped. It stays in `SavedHintClasses`.
3. `LoadSavedHints` calls `InitializeHints()`.
4. `SetupRemoveStaleHints` binds the dismiss handlers to the hints.

With a load scheduled through `ScheduleGameLoadOnMapChange()`, the new level's manager first begins play with all configured hints, and the saved list replaces them when the load is applied.

<!-- TODO: verify against the engine version in use that actor BeginPlay runs before UWorld::OnWorldBeginPlay is broadcast -->

### 3. Teardown

The class has no `EndPlay` override. The dismiss bindings are weak lambdas tied to the manager, so they do not call into a destroyed manager.

## Decoupling & Extension Points

* The manager talks to the save system only through `ILimenSaveObjectInterface`, so any handler can persist it.
* Hint content and presentation stay in `LimenHints`.
* The class can be subclassed in C++. `BeginPlay` and the interface methods remain overridable. Call `Super` in `BeginPlay` and `PostDataLoaded`.

## Limitations & Edge Cases {id="limitations-edge-cases"}

* **Save before load.** In a new world the loaded flag is `false`, so the manager begins with the full configured list. Saving before loading overwrites earlier dismissals.
* **Late spawn.** A manager that begins play after data was loaded into the same world, and receives no load itself, has an empty `SavedHintClasses`. The next save stores no hints for it.
* **Null entries.** An empty entry in `HintClasses` hits a `check` in `SaveHints`.
* **No ID.** Records cannot be matched by deterministic ID, so use one manager per level. `DoesListContainDuplicatedDeterministicIds` logs a warning for it.
* **Missing subsystem.** `BeginPlay` dereferences the game instance and game save subsystem without a null check.

## Related

* [Quick Start: Saveable Hints](limen-game-saves-quickstart-saveable-hints.md)
* [Save Handlers](limen-game-saves-system-save-handlers.md)
* [Module Overview](limen-game-saves-overview.md)
