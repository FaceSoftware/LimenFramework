# ULimenLevelManagerSubsystem

| |
:--- | :--- |
**Module** | `LimenLevels` |
**Header** | `#include "Subsystems/LimenLevelManagerSubsystem.h"` |
**Inherits** | `UGameInstanceSubsystem` |
**Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenLevelManagerSubsystem` provides level-travel operations for a game instance. It reads map references from [`ULimenLevelsDeveloperSettings`](limen-levels-api-ulimen-levels-developer-settings.md), supports the initialization, main-menu, game-end, and indexed gameplay maps, and can also travel to an arbitrary soft-referenced map. `ELevelOpenContext` selects offline local travel or server travel; its `Connect` value is unsupported for opening a level and only produces a warning. Use `ConnectToServer()` to join a server by address.

The subsystem is opt-in. Unreal creates it only when the superclass permits creation and `bUseSubsystem` is enabled in LimenLevels project settings. Its operations ultimately use `UGameplayStatics::OpenLevel`, `APlayerController::ClientTravel`, or `UWorld::ServerTravel`; they are not an asset-loading-only API.

## Properties

The class declares no public or protected properties.

## Functions

### `GetIndexOfGameLevel`

```cpp
static int32 GetIndexOfGameLevel(const UWorld* InLevel);
```
* **Specifiers:** C++ only.
* **Parameters:** `InLevel` — Non-null world whose path is looked up in the configured gameplay map list.
* **Returns:** The matching configured index, or `INDEX_NONE` if no entry matches.
* **Behavior:** Checks `InLevel` is non-null, then delegates to `ULimenLevelsDeveloperSettings::GetGameLevelIndex(InLevel)`.

### `ShouldCreateSubsystem`

```cpp
virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
```
* **Specifiers:** C++ override.
* **Parameters:** `Outer` — The outer object supplied by Unreal's subsystem creation process.
* **Returns:** `false` if the superclass rejects creation; otherwise returns the configured `bUseSubsystem` value.
* **Behavior:** Calls the superclass check first, then queries `ULimenLevelsDeveloperSettings::ShouldUseSubsystem()`.

### `Initialize`

```cpp
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `Collection` — Unreal's subsystem collection.
* **Returns:** No value.
* **Behavior:** Calls `Super::Initialize`. Outside editor builds, it obtains the mutable `UGameMapsSettings` default object; if an initialization level is configured, it sets the game's default map to that soft reference's long package name and saves the config. This changes game-map configuration; it does not initiate travel.

### `Deinitialize`

```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Calls `Super::Deinitialize`; this implementation performs no additional cleanup.

### `OpenInitializationLevel`

```cpp
bool OpenInitializationLevel();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Levels")`
* **Parameters:** None.
* **Returns:** `false` if no initialization map is configured or its package does not exist; `true` after it requests offline travel.
* **Behavior:** Checks whether the soft reference is null, obtains its long package name, and checks that package with `FPackageName::DoesPackageExist`. If the package is missing, it logs a warning and returns `false`; otherwise it requests offline travel through `OpenOfflineLevel_Internal`. It does not synchronously load the world before requesting travel.

### `OpenMainMenu`

```cpp
void OpenMainMenu();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Levels")`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Returns without travel if the main-menu soft reference is null. Otherwise gets its long package name and requests offline travel. It does not check package existence first.

### `OpenGameEndLevel`

```cpp
void OpenGameEndLevel();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Levels")`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Returns without travel if the game-end soft reference is null. Otherwise gets its long package name and requests offline travel. It does not check package existence first.

### `OpenGameLevel`

```cpp
void OpenGameLevel(ELevelOpenContext Context = ELevelOpenContext::Local, const int32 Index = 0, FString Options = TEXT(""));
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Levels")`
* **Parameters:** `Context` — Selects local or server travel; `Connect` is unsupported for opening a level and only logs a warning. Defaults to `Local`. `Index` — Index in configured `GameLevels`; defaults to `0`. `Options` — Additional travel URL options; defaults to an empty string.
* **Returns:** No value.
* **Behavior:** Silently returns for an invalid index. Otherwise reads the configured soft reference at that index and forwards it, the context, and options to `OpenLevel()`.

### `ConnectToServer`

```cpp
void ConnectToServer(const FString& Address, const FString& Options);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Levels")`
* **Parameters:** `Address` — Server address; an empty string is rejected. `Options` — Additional URL options, with or without one leading `?`.
* **Returns:** No value.
* **Behavior:** Returns with a warning if the address is empty or if the subsystem has no world or first player controller. Otherwise removes one leading `?` from the options and calls the private client-travel helper, which appends non-empty options to the address and invokes `ClientTravel` using `TRAVEL_Absolute`.

### `OpenLevel`

```cpp
void OpenLevel(TSoftObjectPtr<UWorld> Level, ELevelOpenContext Context = ELevelOpenContext::Local, FString Options = TEXT(""));
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Levels")`
* **Parameters:** `Level` — Soft reference identifying the target map. `Context` — Travel mode, defaulting to `Local`. `Options` — Additional URL options, defaulting to empty.
* **Returns:** No value.
* **Behavior:** Converts the map reference to its long package name and removes one leading `?` from the options string. `Local` calls the offline helper, which uses `UGameplayStatics::OpenLevel` with `bAbsolute` set to `true`. `Connect` logs a warning directing the caller to `ConnectToServer()` and does not travel. `Server` calls the server-travel helper, which appends `?listen` and then any options before invoking `UWorld::ServerTravel`. This method does not validate or load `Level` before dispatch.

### `OpenLevelWithGameMode`

```cpp
void OpenLevelWithGameMode(TSoftObjectPtr<UWorld> Level, ELevelOpenContext Context = ELevelOpenContext::Local, TSubclassOf<AGameModeBase> GameMode = nullptr, FString Options = TEXT(""));
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Levels")`
* **Parameters:** `Level` — Target map. `Context` — Travel mode, defaulting to `Local`. `GameMode` — Optional game-mode class. `Options` — Additional URL options, defaulting to empty.
* **Returns:** No value.
* **Behavior:** When `GameMode` is non-null, appends `?game=` and the class path to `Options`, then forwards all values to `OpenLevel()`. The method concatenates this option directly and does not normalize existing URL-option separators.

### `RedoLastLevelTravel`

```cpp
void RedoLastLevelTravel();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Levels")`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Uses `check` to require a game instance, reads the current world context's `LastURL`, and replays it. On a dedicated server it calls `ServerTravel` and verifies success; otherwise it uses `check` to require a first player controller and calls `ClientTravel` using `TRAVEL_Absolute`. The implementation assumes the game instance has a world context and that `GetWorld()` is valid.

### `IsGameLevelIndexValid`

```cpp
bool IsGameLevelIndexValid(const int32 Index) const;
```
* **Specifiers:** C++ only.
* **Parameters:** `Index` — Candidate index in the configured gameplay map array.
* **Returns:** `true` if the settings array contains that index, otherwise `false`.
* **Behavior:** Checks that the default settings object exists and delegates to its `IsGameLevelIndexValid()` implementation.

### `GetGameLevelIndex`

```cpp
int32 GetGameLevelIndex(const UWorld* InLevel) const;
```
* **Specifiers:** C++ only.
* **Parameters:** `InLevel` — World whose map path is to be matched.
* **Returns:** Matching configured index, or `INDEX_NONE` if unmatched.
* **Behavior:** Delegates to `ULimenLevelsDeveloperSettings::GetGameLevelIndex(InLevel)`. Unlike the static `GetIndexOfGameLevel()` entry point, this method does not check `InLevel` itself; the settings overload converts it to a soft object path, whose validity is checked by the delegated overload.

### Private travel helpers

These implementation-only methods are private and are not directly callable from gameplay code.

#### `OpenServerLevel_Internal`

```cpp
void OpenServerLevel_Internal(const FString& LevelName, const FString& Options = TEXT(""));
```
* **Behavior:** Builds a travel URL from `LevelName` followed by `?listen`, appends `?` and the options when non-empty, then calls `GetWorld()->ServerTravel(TravelURL, false, false)`.

#### `ConnectToServer_Internal`

```cpp
void ConnectToServer_Internal(const FString& IPAddress, const FString& Options = TEXT(""));
```
* **Behavior:** Builds a URL from the address and appends `?` plus non-empty options, then sends the first player controller through `ClientTravel` with `TRAVEL_Absolute` and `bSeamless` false.

#### `OpenOfflineLevel_Internal`

```cpp
void OpenOfflineLevel_Internal(const FString& LevelName, const FString& Options = TEXT(""));
```
* **Behavior:** Calls `UGameplayStatics::OpenLevel(this, FName(LevelName), true, Options)` to perform offline travel with an absolute map name.

## Lifecycle & Usage Notes

Unreal owns this `UGameInstanceSubsystem`; acquire it from the relevant game instance and account for it being absent when **Use Subsystem** is disabled. `Initialize()` only updates the engine's default-map config in non-editor builds, and only when a non-null initialization reference is set. Travel methods expect the world and, for client travel, a first player controller to be available. `OpenLevel()` accepts a soft reference but does not synchronously load it before travel. `OpenGameLevel()` silently ignores out-of-range indices, while `Connect` passed to a level-opening method logs a warning and performs no travel.

## Related

* [Level Travel](limen-levels-system-level-travel.md)
* [Quick Start: Level Travel](limen-levels-quickstart-level-travel.md)
* [Module Overview](limen-levels-overview.md)
* [`ELevelOpenContext`](limen-levels-api-e-level-open-context.md)
* [`ULimenLevelsDeveloperSettings`](limen-levels-api-ulimen-levels-developer-settings.md)