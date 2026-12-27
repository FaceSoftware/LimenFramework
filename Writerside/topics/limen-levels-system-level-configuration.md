# Level Configuration

| |
:--- | :--- |
**Module** | `LimenLevels` |
**Entry Point** | `ULimenLevelsDeveloperSettings` (static functions) |
**Dependencies** | Public: `Core`, `CoreUObject`, `DeveloperSettings`, `Engine`. Private: `Slate`, `SlateCore` |

## Overview & Problem Solved

Game code often needs to know which map is the main menu, which one ends the game, and what comes after the current level. Hard-coding map names spreads that knowledge through Blueprints and C++. This system keeps it in one configured registry, edited in Project Settings, and exposes it through static C++ functions.

Use it for a fixed set of special levels and a linear, ordered list of game levels. It stores only map references: there are no per-level names, thumbnails, unlock state, branching, or game mode assignments. It does not travel anywhere; that is the job of [Level Travel](limen-levels-system-level-travel.md).

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`ULimenLevelsDeveloperSettings`](limen-levels-api-ulimen-levels-developer-settings.md) | `UDeveloperSettings` subclass declared with `UCLASS(Config="Limen", DefaultConfig)`. Stores the registry and the subsystem toggle, and provides the static queries. |

### Configured Values

All properties are `protected` and declared `EditAnywhere, Config, Category="Limen"`.

Property | Type | Default | Meaning |
:--- | :--- | :--- | :--- |
`bUseSubsystem` | `bool` | `false` | Whether `ULimenLevelManagerSubsystem` is created. |
`InitializationLevel` | `TSoftObjectPtr<UWorld>` | Empty | First level of the startup flow. |
`MainMenuLevel` | `TSoftObjectPtr<UWorld>` | Empty | Main menu level. |
`GameEndLevel` | `TSoftObjectPtr<UWorld>` | Empty | Level shown when the game ends. |
`GameLevels` | `TArray<TSoftObjectPtr<UWorld>>` | Empty | Ordered playable levels. The array index is the level index. |

### Static Queries

Function | Result |
:--- | :--- |
`GetInitializationLevel()` | Copy of `InitializationLevel`; can be null. |
`GetMainMenuLevel()` | Copy of `MainMenuLevel`; can be null. |
`GetGameEndLevel()` | Copy of `GameEndLevel`; can be null. |
`GetGameLevel(Index)` | Entry at `Index`. An invalid index fails a `check`. |
`GetGameLevelIndex(const FSoftObjectPath&)` | First matching index, or `INDEX_NONE`. An invalid (empty) path fails a `check`. |
`GetGameLevelIndex(const UWorld*)` | Builds a soft object path from the world and calls the overload above. |
`IsGameLevelIndexValid(Index)` | `true` if `Index` is inside the array bounds. It does not check that the entry is assigned. |
`ShouldUseSubsystem()` | Value of `bUseSubsystem`. |

None of these functions is a `UFUNCTION`, so Blueprint cannot call them and cannot read the properties.

### Settings Page Placement

The constructor sets `CategoryName` to `Game` and `SectionName` to `Limen - Levels`. `GetContainerName()` returns `Project`. In editor builds, `GetSectionText()` returns the section name as the page title.

The `Game` category only decides where the page appears. The config file is named by the class's `Config="Limen"` specifier.

## Lifecycle & Data Flow

### Initialization

The module has no boot logic. The engine creates the class default object, runs the constructor, and applies the `Limen` config hierarchy to it. The project file in that hierarchy is `Config/DefaultLimen.ini`:

```ini
[/Script/LimenLevels.LimenLevelsDeveloperSettings]
bUseSubsystem=True
InitializationLevel=/Game/Maps/L_Init.L_Init
MainMenuLevel=/Game/Maps/L_MainMenu.L_MainMenu
GameEndLevel=/Game/Maps/L_GameEnd.L_GameEnd
+GameLevels=/Game/Maps/L_Level01.L_Level01
+GameLevels=/Game/Maps/L_Level02.L_Level02
```

### Runtime Execution

1. A caller invokes one of the static functions.
2. The function reads `GetDefault<ULimenLevelsDeveloperSettings>()` and asserts that it exists.
3. Role and index getters return the soft pointer by value. Nothing is loaded.
4. `GetGameLevelIndex` scans `GameLevels` linearly and compares full soft object paths: package path, asset name, and sub-path. Two maps with the same asset name in different folders therefore resolve independently.

No values are cached and no delegate fires.

### Teardown

The system owns no handles, delegates, or spawned objects. The default object is managed by the engine.

## Where Project Settings Saves Edits

The class is declared with `Config="Limen"` and `DefaultConfig`. The engine therefore saves Project Settings edits to the project's `Config/DefaultLimen.ini`, the same file you can edit by hand.

<tip>
<p>Commit <code>Config/DefaultLimen.ini</code> to version control so that other machines and build agents use the same level list.</p>
</tip>

## Decoupling & Extension Points

* **No dependency on travel.** The queries work when `bUseSubsystem` is `false`, so you can use the registry with your own travel code.
* **No virtual query hooks.** The static functions always read the default object of `ULimenLevelsDeveloperSettings`. Subclassing the settings does not redirect them.
* **Runtime changes.** The properties are `protected` and have no setters. The module's automation test changes `GameLevels` through property reflection.

## Limitations & Edge Cases

* **Play In Editor.** PIE adds a `UEDPIE_<N>_` prefix to the world package name. `GetGameLevelIndex(const UWorld*)` does not strip it, so a PIE world is not expected to match its configured path and returns `INDEX_NONE`. Strip the prefix yourself, as shown in the [Quick Start](limen-levels-quickstart-level-configuration.md).

  <!-- TODO: verify in the editor that GetGameLevelIndex(const UWorld*) returns INDEX_NONE for a PIE world -->
* **Null world.** `GetGameLevelIndex(const UWorld*)` with `nullptr` produces an invalid path and fails the `check`.
* **Duplicate entries.** Only the first matching index is returned.
* **Empty entries.** An unassigned array element is a valid index that returns a null soft pointer.
* **Cooking.** The module does not register configured maps with the cooker. Make sure they are included in your packaged build.
* **Replication.** Nothing is replicated. Server and clients each read their own configuration.
* **Threading.** There is no synchronization. Read and modify the settings on the game thread.

## Automated Test

`Private/Tests/LimenLevelSettingsTests.cpp` defines `Limen.Levels.Settings.PathLookup` (compiled when `WITH_DEV_AUTOMATION_TESTS` is set). It checks that lookups use full paths, that an unconfigured path with a matching asset name is rejected, that out-of-range indices are invalid, and that lookup does not load assets.

## Related

* [Quick Start: Level Configuration](limen-levels-quickstart-level-configuration.md)
* [Level Travel](limen-levels-system-level-travel.md)
* [Module Overview](limen-levels-overview.md)
