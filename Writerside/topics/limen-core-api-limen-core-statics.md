# ULimenCoreStatics

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintLibraries/LimenCoreStatics.h"` |
| **Inherits** | `UBlueprintFunctionLibrary` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

This Blueprint function library collects general-purpose static functions that do not need a persistent UObject: Limen logging, editor/world queries, post-process options, time/date strings, world actor searches, navigation reachability, game-map/settings reads, string replacement, and packet-loss reads. Use it for these one-shot helpers; it owns no state or lifecycle. `FPair`, `ELogType`, `EMinimalWorldTypes`, and `ELimenComparisonOperator` are separate public types declared in the same header.

## Properties

No instance properties; every operation is static. `FPair` is documented separately.

## Functions

### `LimenLog`
```cpp
static void LimenLog(const UObject* Caller, const FString LogText,
    const ELogType Verbosity = ELogType::Log, const bool bPrintToScreen = true, FName Key = NAME_None);
```
* **Specifiers:** `BlueprintCallable`, category `Limen|Debug`, world-context caller, Development metadata.
* **Parameters:** `Caller` supplies class/world context; `LogText` is logged text; `Verbosity` is `Log`, `Warning`, or `Error`; `bPrintToScreen` controls non-shipping screen output; `Key` replaces prior screen messages with the same key.
* **Returns:** None.
* **Behavior:** Writes through `LogLimen` with caller name/class prefix and selects the shared duration/color for the severity. In non-shipping builds it prints `Class: message` when requested. A null caller is not checked before the logging macro dereferences it; `None` reaches `checkNoEntry()`.

### `StaticLimenLog`
```cpp
static void StaticLimenLog(const FString FunctionName, const FString LogText,
    const ELogType Verbosity = ELogType::Log, const bool bPrintToScreen = true, FName Key = NAME_None);
```
* **Specifiers:** `BlueprintCallable`, category `Limen|Debug`.
* **Parameters:** `FunctionName` labels static call sites; remaining arguments match `LimenLog`.
* **Returns:** None.
* **Behavior:** Logs through `LogLimen` using the supplied function label and severity-specific on-screen style. Non-shipping screen display uses `GWorld`; `None` reaches `checkNoEntry()`.

### `IsGamePlayingInEditor`
```cpp
static void IsGamePlayingInEditor(bool& bIsEditorGame);
```
* **Specifiers:** `BlueprintCallable`, bool expanded to execution pins.
* **Parameters:** `bIsEditorGame` receives the compile-time editor-support result.
* **Returns:** None.
* **Behavior:** Sets true when compiled with `WITH_EDITOR`, otherwise false; it does not inspect a particular world instance.

### `SetDynamicGlobalIlluminationMethod`
```cpp
static void SetDynamicGlobalIlluminationMethod(APostProcessVolume* PostProcessVolume,
    EDynamicGlobalIlluminationMethod::Type NewMethod);
```
* **Specifiers:** `BlueprintCallable`, category `Limen|Post Process`.
* **Parameters:** `PostProcessVolume` is the target volume; `NewMethod` is the engine GI method.
* **Returns:** None.
* **Behavior:** Assigns `PostProcessVolume->Settings.DynamicGlobalIlluminationMethod`. The implementation does not null-check the volume.

### `SetReflectionMethod`
```cpp
static void SetReflectionMethod(APostProcessVolume* PostProcessVolume, EReflectionMethod::Type NewMethod);
```
* **Specifiers:** `BlueprintCallable`, category `Limen|Post Process`.
* **Parameters:** Target post-process volume and engine reflection method.
* **Returns:** None.
* **Behavior:** Assigns the volume's reflection method; the volume is not null-checked.

### `GetCurrentTime`
```cpp
static FText GetCurrentTime();
```
* **Specifiers:** `BlueprintCallable`, category `Limen|Time`.
* **Parameters:** None.
* **Returns:** Local system time formatted `HH:MM:SS` with two-digit hour/minute/second.
* **Behavior:** Reads `FDateTime::Now()` and builds a zero-padded 24-hour string.

### `GetCurrentDate`
```cpp
static FText GetCurrentDate();
```
* **Specifiers:** `BlueprintCallable`, category `Limen|Time`.
* **Parameters:** None.
* **Returns:** A string such as `December 7th, 2026` as `FText`.
* **Behavior:** Maps month to English name and appends an ordinal suffix based on the last digit of the day. Consequently the implementation also gives `11st`, `12nd`, and `13rd`; it does not special-case teen days.

### `GetActorWithName`
```cpp
static AActor* GetActorWithName(const UObject* Caller, const FString& ActorName);
```
* **Specifiers:** `BlueprintCallable`, world-context caller.
* **Parameters:** `Caller` resolves the world; `ActorName` is compared with each actor's `GetName()`.
* **Returns:** First matching actor or `nullptr` if no actor matches.
* **Behavior:** Iterates all actors in the world and returns on exact name equality. World resolution uses assert mode.

### `GetActorWithTag`
```cpp
static AActor* GetActorWithTag(const UObject* Caller, const FName& Tag);
```
* **Specifiers:** `BlueprintCallable`, world-context caller.
* **Parameters:** Caller context and actor `FName` tag.
* **Returns:** First actor whose `Tags` array contains the name, or `nullptr`.
* **Behavior:** Performs a linear actor/tag scan; world resolution uses assert mode.

### `GetWorldType`
```cpp
static EMinimalWorldTypes GetWorldType(const UObject* Caller);
```
* **Specifiers:** `BlueprintCallable`, world context, enum expanded to execution pins.
* **Parameters:** `Caller` resolves the world.
* **Returns:** Corresponding reduced world type.
* **Behavior:** Maps the supported `EWorldType` variants; unhandled values return the zero-initialized enum value. World lookup uses assert mode.

### `AreLocationsReachableByNavigation`
```cpp
static bool AreLocationsReachableByNavigation(const UObject* WorldContext, const FVector& Start, const FVector& End);
```
* **Specifiers:** `BlueprintCallable`, `BlueprintPure`, world context.
* **Parameters:** Context resolves the world; `Start` and `End` are navigation locations.
* **Returns:** True only if a valid, complete (non-partial) path is found.
* **Behavior:** Gets the current navigation system and synchronously asks for a path. Missing navigation system or invalid/partial path returns false; world context is resolved with assert mode.

### `GetGameDefaultMap`
```cpp
static FString GetGameDefaultMap();
```
* **Specifiers:** `BlueprintCallable`, `BlueprintPure`.
* **Parameters:** None.
* **Returns:** `UGameMapsSettings::GetGameDefaultMap()` result.
* **Behavior:** Reads the configured default game map name.

### `GetGameTransitionMap`
```cpp
static FString GetGameTransitionMap();
```
* **Specifiers:** `BlueprintCallable`, `BlueprintPure`.
* **Parameters:** None.
* **Returns:** Configured transition-map asset name.
* **Behavior:** Reads `TransitionMap` from the default `UGameMapsSettings` object.

### `SetCharacterAtIndex`
```cpp
static bool SetCharacterAtIndex(const FString& String, const int32 Index, const FString& Char, FString& OutString);
```
* **Specifiers:** `BlueprintCallable`, category `Limen|String`, bool expanded to execution pins.
* **Parameters:** `String` source; `Index` must be a valid character index; `Char` must be nonempty (only its first character is used); `OutString` receives the result on success.
* **Returns:** True if replaced; false for invalid index or empty replacement.
* **Behavior:** On failure leaves `OutString` untouched. On success copies the source, replaces the indexed character, and writes the new string.

### `GetProjectTitle`
```cpp
static FString GetProjectTitle();
```
* **Specifiers:** `BlueprintCallable`, `BlueprintPure`, category `Game Config`.
* **Parameters:** None.
* **Returns:** `GeneralProjectSettings.ProjectName` from `GGameIni`.
* **Behavior:** Reads the project title through `GConfig`; the implementation verifies the read.

### `GetProjectVersion`
```cpp
static FString GetProjectVersion();
```
* **Specifiers:** `BlueprintCallable`, `BlueprintPure`, category `Game Config`.
* **Parameters:** None.
* **Returns:** `GeneralProjectSettings.ProjectVersion` from `GGameIni`.
* **Behavior:** Reads the configured version and verifies the config read.

### `GetCopyrightNotice`
```cpp
static FString GetCopyrightNotice();
```
* **Specifiers:** `BlueprintCallable`, `BlueprintPure`, category `Game Config`.
* **Parameters:** None.
* **Returns:** Configured copyright notice, or empty string if `GConfig` is unavailable.
* **Behavior:** Reads `GeneralProjectSettings.CopyrightNotice` from `GGameIni`; verifies the config read when config exists.

### `GetPacketLoss`
```cpp
static void GetPacketLoss(APlayerController* PC, float& InLoss, float& OutLoss);
```
* **Specifiers:** `BlueprintCallable`, category `Network`.
* **Parameters:** `PC` is the player controller; `InLoss` and `OutLoss` receive connection percentages when a net connection exists.
* **Returns:** None.
* **Behavior:** Null controller or missing connection returns without assigning either output. Otherwise reads inbound and outbound loss percentages from `UNetConnection`.

## Lifecycle & Usage Notes

These are stateless helpers. World-context functions assume a resolvable context and several use assert-mode lookup. The functions that read/write `UGameUserSettings` are instead documented on [`ULimenGraphicSettingsLibrary`](limen-core-api-limen-graphic-settings-library.md). The header also provides two inline C++ free-function `LimenLog` overloads that forward to the corresponding static logging method.

## Related
* [Core Utilities](limen-core-system-core-utilities.md)
* [Quick Start](limen-core-quickstart-core-utilities.md)
* [`ELogType`](limen-core-api-e-log-type.md)
* [`EMinimalWorldTypes`](limen-core-api-e-minimal-world-types.md)
* [`FPair`](limen-core-api-pair.md)