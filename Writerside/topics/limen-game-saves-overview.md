# LimenGameSaves Module

`LimenGameSaves` is a runtime module in the [Limen](limen-overview.md) plugin and loads in the `Default` phase. It manages a single game-progress save slot: a game instance subsystem builds the save payload from a configurable list of save handlers, writes it asynchronously, reads it back, and shows a modal when saving or restoring fails. It also provides a hints manager actor that can persist which hints have not been dismissed.

The module builds on the `LimenSaveSystem` module, which supplies the disk backend (`ULimenSaveSubsystem`), the save records (`FObjectSaveData`, `FActorSaveData`), and the save-object interface (`ILimenSaveObjectInterface`). Those types are outside this module, so these topics describe them only as far as `LimenGameSaves` uses them.

The module ships **no concrete save handler** for production use. Until your project supplies one and lists it in Project Settings, a save contains only the game level index.

## Dependencies

| Visibility | Modules |
| :--- | :--- |
| Public | `Core`, `CoreUObject`, `Engine`, `LimenSaveSystem`, `DeveloperSettings`, `LimenModals`, `LimenHints` |
| Private | `Slate`, `SlateCore`, `LimenCore`, `LimenInteraction`, `LimenObjectives`, `LimenTools`, `LimenWeapons`, `LimenLevels`, `LimenThreadPool` |

What the module's source uses them for:

| Module | Use |
| :--- | :--- |
| `LimenSaveSystem` | Persistence, save records, and the save-object interface. |
| `LimenModals` | Save and load failure modals. |
| `LimenHints` | Base class of `ALimenSaveableHintsManager`. |
| `LimenLevels` | Game level index and return to the main menu. |
| `LimenCore` | Logging macros. |
| `LimenThreadPool` | Used by the world integration tests. |

No source file in the module includes a header from `LimenInteraction`, `LimenObjectives`, `LimenTools`, or `LimenWeapons`.

`Limen.uplugin` declares the plugins `EnhancedInput`, `LimenInteraction`, `LimenCore`, `LimenProceduralGeneration`, and `FMODStudio` as required.

Add the module to your own `.Build.cs`:

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenGameSaves", "LimenSaveSystem" });
```

## Module Startup

`FLimenGameSavesModule::StartupModule()` and `FLimenGameSavesModule::ShutdownModule()` are empty. The module registers nothing by hand.

## Systems

| System | What it covers | Quick Start |
| :--- | :--- | :--- |
| [Game Save Subsystem](limen-game-saves-system-save-subsystem.md) | Save, load, delete, state delegates, deferred load on map change, failure modals, and Project Settings. | [Quick Start](limen-game-saves-quickstart-save-subsystem.md) |
| [Save Handlers](limen-game-saves-system-save-handlers.md) | The extension point that captures gameplay data into the save and applies it back to the world. | [Quick Start](limen-game-saves-quickstart-save-handlers.md) |
| [Saveable Hints](limen-game-saves-system-saveable-hints.md) | A hints manager that remembers which hints have not been dismissed. | [Quick Start](limen-game-saves-quickstart-saveable-hints.md) |

## API Reference

| Type | Header | System |
| :--- | :--- | :--- |
| [`ULimenGameSaveSubsystem`](limen-game-saves-api-ulimen-game-save-subsystem.md) | `Subsystems/LimenGameSaveSubsystem.h` | Game Save Subsystem |
| [`ULimenGameSaveData`](limen-game-saves-api-ulimen-game-save-data.md) | `SaveData/LimenGameSaveData.h` | Game Save Subsystem |
| [`ULimenGameSavesDeveloperSettings`](limen-game-saves-api-ulimen-game-saves-developer-settings.md) | `Developer/LimenGameSavesDeveloperSettings.h` | Game Save Subsystem |
| `FGameSaveDelegate`, `FGameSaveState` ([subsystem API](limen-game-saves-api-ulimen-game-save-subsystem.md)) | `Subsystems/LimenGameSaveSubsystem.h` | Game Save Subsystem |
| [`ULimenSavesHandler`](limen-game-saves-api-ulimen-saves-handler.md) | `SavesHandlers/LimenSavesHandler.h` | Save Handlers |
| [`ALimenSaveableHintsManager`](limen-game-saves-api-alimen-saveable-hints-manager.md) | `GameplayManagers/LimenSaveableHintsManager.h` | Saveable Hints |
| [`FLimenGameSavesModule`](limen-game-saves-api-flimen-game-saves-module.md) | `LimenGameSaves.h` | Module |

## Known Issues

Read these before using the module. Each system page has the details.

* A save file that exists but cannot be read produces no modal, only the `LoadingFailed` state.
* Loading a slot that has no file **writes a new save** from the current world.
* Restoring is not transactional. Handlers that ran before a failing one stay applied.
* Each save builds a new payload, so data that no handler captures is dropped.
* `bAutoLoadGameOnBeginPlay` is a Play-In-Editor testing aid. Standalone and packaged games must call `ScheduleGameLoadOnMapChange()` or `LoadCurrentGame` themselves.

## Automation Tests

The tests in `Private/Tests/` run only with `WITH_DEV_AUTOMATION_TESTS`. The helper classes declared in the two test headers, and the two world-test class implementations, are outside that guard.

| Test | What it checks |
| :--- | :--- |
| `Limen.GameSaves.MemoryRoundTrip` | `ULimenGameSaveData` survives serialization to memory. |
| `Limen.GameSaves.HandlerIds` | Duplicate and missing deterministic ID detection. |
| `Limen.GameSaves.Failures.*` | Invalid handler records, save result states, rollback to the previous payload, and late completion after `Deinitialize`. |
| `Limen.GameSaves.Persistence.DiskRoundTrip` | Synchronous save, load, overwrite, delete, and wrong-class rejection in `ULimenSaveSubsystem`. |
| `Limen.GameSaves.Async.*` | Invalid and overlapping requests, missing slot, write failure, and teardown while pending. |
| `LimenIntegration.Persistence.Write` / `.Read` / `.Delete` | Persistence across editor processes. Needs `-LimenPersistenceId=<32 digit GUID>`. |
| `LimenIntegration.Persistence.World.Write` / `.Read` / `.Delete` | A full actor round trip through `ULimenGameSaveSubsystem` across processes. |
| `LimenPerformance.GameSaves.HandlerPayloadScaling` | Timing measurements for different handler counts and payload sizes. It sets no budgets. |
| `LimenStress.GameSaves.AsyncCyclesAndDeinitialize` | Repeated async cycles with teardown while operations are pending. |

> The `World` integration tests use the real slot `GameSaves/GameSlot01`. They require `-LimenAllowGameSlotAutomation`, `-LimenPersistenceId=<GUID>`, and an absolute `-UserDir=<disposable directory>/LimenWorld_<GUID>` outside the project's `Saved` directory.
>
{style="warning"}
