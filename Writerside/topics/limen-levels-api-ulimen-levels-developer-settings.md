# ULimenLevelsDeveloperSettings

| |
:--- | :--- |
**Module** | `LimenLevels` |
**Header** | `#include "Developer/LimenLevelsDeveloperSettings.h"` |
**Inherits** | `UDeveloperSettings` |
**Reflection** | `UCLASS(Config="Limen", DefaultConfig)` |

## Purpose & Role

`ULimenLevelsDeveloperSettings` is the project-level source of the maps used by the LimenLevels flow. It stores the initialization, main-menu, and game-end maps, plus an ordered array of gameplay maps. The manager subsystem reads these values when it performs map travel; callers can also use its static accessors to query the configured maps and game-map indices without acquiring the subsystem.

The settings object appears in Project Settings under **Game > Limen - Levels**. The `bUseSubsystem` setting is independent of whether the settings can be read: it controls whether `ULimenLevelManagerSubsystem` is created. Its constructor default is `false`.

## Properties

Name | Type | Default | Specifiers | Description |
:--- | :--- | :--- | :--- | :--- |
`bUseSubsystem` | `bool` | `false` | `EditAnywhere, Config, Category="Limen"` | Enables creation of the level manager subsystem. `ShouldUseSubsystem()` reads this value; settings accessors remain available even when it is false. |
`InitializationLevel` | `TSoftObjectPtr<UWorld>` | Unset | `EditAnywhere, Config, Category="Limen"` | Optional map treated as the initialization level. The subsystem may persist it as the packaged game's default map and can explicitly travel to it. |
`MainMenuLevel` | `TSoftObjectPtr<UWorld>` | Unset | `EditAnywhere, Config, Category="Limen"` | Optional map opened by `OpenMainMenu()`. |
`GameEndLevel` | `TSoftObjectPtr<UWorld>` | Unset | `EditAnywhere, Config, Category="Limen"` | Optional map opened by `OpenGameEndLevel()`. |
`GameLevels` | `TArray<TSoftObjectPtr<UWorld>>` | Empty | `EditAnywhere, Config, Category="Limen"` | Ordered list of gameplay maps. The manager uses indices into this array; lookups compare soft object paths. |

## Functions

### `GetInitializationLevel`

```cpp
static TSoftObjectPtr<UWorld> GetInitializationLevel();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The configured `InitializationLevel` soft reference.
* **Behavior:** Reads the class default settings object with `GetDefault` and returns its property. It checks that the settings object exists with `check`; it does not load the map.

### `GetMainMenuLevel`

```cpp
static TSoftObjectPtr<UWorld> GetMainMenuLevel();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The configured `MainMenuLevel` soft reference.
* **Behavior:** Reads the class default settings object and checks that it exists. It does not load the map.

### `GetGameEndLevel`

```cpp
static TSoftObjectPtr<UWorld> GetGameEndLevel();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The configured `GameEndLevel` soft reference.
* **Behavior:** Reads the class default settings object and checks that it exists. It does not load the map.

### `GetGameLevel`

```cpp
static TSoftObjectPtr<UWorld> GetGameLevel(const int32 Index);
```
* **Specifiers:** C++ only.
* **Parameters:** `Index` — Zero-based index into `GameLevels`; it must be a valid array index.
* **Returns:** The soft reference at that index.
* **Behavior:** Checks that the settings object exists and that the index is valid, then returns the array element. An invalid index triggers Unreal's `check` rather than returning an empty reference.

### `GetGameLevelIndex` (soft path)

```cpp
static int32 GetGameLevelIndex(const FSoftObjectPath& Level);
```
* **Specifiers:** C++ only.
* **Parameters:** `Level` — Valid soft object path to compare with the configured gameplay maps. The implementation checks `Level.IsValid()`.
* **Returns:** The first matching array index, or `INDEX_NONE` if no configured entry has the same soft object path.
* **Behavior:** Iterates through `GameLevels` in order, compares each entry's `ToSoftObjectPath()` to `Level`, and stops at the first match. It checks that the settings object exists.

### `GetGameLevelIndex` (world)

```cpp
static int32 GetGameLevelIndex(const UWorld* Level);
```
* **Specifiers:** C++ only.
* **Parameters:** `Level` — Non-null world instance converted to a soft object path and looked up in the configured list. A null or otherwise invalid path reaches the `check` in the path overload.
* **Returns:** The matching index, or `INDEX_NONE` if its path does not match an entry.
* **Behavior:** Constructs an `FSoftObjectPath` from the supplied world and delegates to the soft-path overload. The overload checks that the resulting path is valid.

### `IsGameLevelIndexValid`

```cpp
static bool IsGameLevelIndexValid(const int32 Index);
```
* **Specifiers:** C++ only.
* **Parameters:** `Index` — Index to test against `GameLevels`.
* **Returns:** `true` when the index is within the array bounds; otherwise `false`.
* **Behavior:** Reads the default settings object, checks it exists, and returns `GameLevels.IsValidIndex(Index)`.

### `ShouldUseSubsystem`

```cpp
static bool ShouldUseSubsystem();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The configured `bUseSubsystem` value.
* **Behavior:** Reads the default settings object, checks it exists, and returns the subsystem-enable flag.

### `ULimenLevelsDeveloperSettings`

```cpp
ULimenLevelsDeveloperSettings();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Sets the settings category to `Game`, the section name to `Limen - Levels`, and `bUseSubsystem` to `false`. The map references and array retain their default empty values.

### `GetContainerName`

```cpp
virtual FName GetContainerName() const override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** `Project`.
* **Behavior:** Places this settings section in the Project Settings container.

### `GetSectionText` (editor only)

```cpp
virtual FText GetSectionText() const override;
```
* **Specifiers:** C++ override, compiled only when `WITH_EDITOR` is defined.
* **Parameters:** None.
* **Returns:** An `FText` created from `SectionName` (`Limen - Levels`).
* **Behavior:** Supplies the section display text for the editor settings UI.

## Lifecycle & Usage Notes

Unreal owns this developer-settings object as class default configuration; consumers normally query it through the static methods rather than constructing it. The map fields are soft references, so the accessors do not synchronously load map assets. `GetGameLevel()` requires a valid index and asserts on invalid input; call `IsGameLevelIndexValid()` first when the index may come from runtime input. `GetGameLevelIndex(const FSoftObjectPath&)` also asserts if passed an invalid path.

## Related

* [Level Configuration](limen-levels-system-level-configuration.md)
* [Quick Start: Level Configuration](limen-levels-quickstart-level-configuration.md)
* [Module Overview](limen-levels-overview.md)
* [`ULimenLevelManagerSubsystem`](limen-levels-api-ulimen-level-manager-subsystem.md)