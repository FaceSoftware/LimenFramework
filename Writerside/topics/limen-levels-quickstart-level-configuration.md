# Level Configuration

## Prerequisites

* **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`:
  ```json
  { "Name": "LimenCore", "Enabled": true }
  ```
* **Module Dependency:** Add `"LimenLevels"` to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenLevels" });
  ```
* **Required Setup:** List your maps in `Config/DefaultLimen.ini`. Create the file if it does not exist, and use your own map paths:
  ```ini
  [/Script/LimenLevels.LimenLevelsDeveloperSettings]
  MainMenuLevel=/Game/Maps/L_MainMenu.L_MainMenu
  GameEndLevel=/Game/Maps/L_GameEnd.L_GameEnd
  +GameLevels=/Game/Maps/L_Level01.L_Level01
  +GameLevels=/Game/Maps/L_Level02.L_Level02
  ```
  You can instead fill in **Project Settings > Game > Limen - Levels**, which saves to the same file.

Reading the registry does not require **Use Subsystem** to be enabled.

## Minimal C++ Integration

The example is an actor that finds the current level in the game level list and logs the next one. Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers

`LevelProgressPrinter.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelProgressPrinter.generated.h"

UCLASS()
class MYGAME_API ALevelProgressPrinter : public AActor
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
};
```

### 2. Core Usage

`LevelProgressPrinter.cpp`:

```cpp
#include "LevelProgressPrinter.h"

#include "Developer/LimenLevelsDeveloperSettings.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogLevelProgress, Log, All);

void ALevelProgressPrinter::BeginPlay()
{
	Super::BeginPlay();

	// PIE renames the world package (UEDPIE_0_...), so strip the prefix before the lookup.
	const FSoftObjectPath CurrentLevel(UWorld::RemovePIEPrefix(GetWorld()->GetPathName()));
	const int32 CurrentIndex = ULimenLevelsDeveloperSettings::GetGameLevelIndex(CurrentLevel);

	if (CurrentIndex == INDEX_NONE)
	{
		UE_LOG(LogLevelProgress, Log, TEXT("%s is not a game level"), *CurrentLevel.ToString());
		return;
	}

	UE_LOG(LogLevelProgress, Log, TEXT("Current game level index: %d"), CurrentIndex);

	// GetGameLevel asserts on a bad index, so validate first.
	const int32 NextIndex = CurrentIndex + 1;
	if (!ULimenLevelsDeveloperSettings::IsGameLevelIndexValid(NextIndex))
	{
		UE_LOG(LogLevelProgress, Log, TEXT("This is the last game level"));
		return;
	}

	const TSoftObjectPtr<UWorld> NextLevel = ULimenLevelsDeveloperSettings::GetGameLevel(NextIndex);
	UE_LOG(LogLevelProgress, Log, TEXT("Next level: %s"), *NextLevel.ToString());
}
```

## Verification

Place `ALevelProgressPrinter` in `L_Level01` and press **Play**. With the configuration above, the Output Log shows:

```text
LogLevelProgress: Current game level index: 0
LogLevelProgress: Next level: /Game/Maps/L_Level02.L_Level02
```

You can also run the automation test `Limen.Levels.Settings.PathLookup`.

## Common Pitfalls

* **`INDEX_NONE` in the editor.** Passing a PIE world straight to `GetGameLevelIndex` does not match the configured path. Remove the PIE prefix as in the example.
* **Assert in `GetGameLevel`.** Call `IsGameLevelIndexValid` first.
* **Empty soft pointer.** Role getters and unassigned array entries can be null. Check `IsNull()` before using the result.
* **Settings missing on another machine.** Commit `Config/DefaultLimen.ini`. See [Where Project Settings saves edits](limen-levels-system-level-configuration.md#where-project-settings-saves-edits).
* **Map missing in a packaged build.** The module does not register configured maps with the cooker. Include them in packaging.
* **Wrong path format.** Use the full object path, for example `/Game/Maps/L_Level01.L_Level01`, not just the map name.
* **No Blueprint nodes.** The queries are C++ only. Wrap them in your own `UBlueprintFunctionLibrary` if Blueprint needs them.

## Next Steps

* [Architecture: Level Configuration](limen-levels-system-level-configuration.md)
* [Level Travel](limen-levels-quickstart-level-travel.md)
* [`ULimenLevelsDeveloperSettings` API Reference](limen-levels-api-ulimen-levels-developer-settings.md)
* [Module Overview](limen-levels-overview.md)
