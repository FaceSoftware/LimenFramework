# Saveable Hints

## Prerequisites

- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`. `Limen` requires `LimenCore`.
- **Module Dependency:** Add the modules to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenGameSaves", "LimenSaveSystem", "LimenHints" });
  ```
- **Required Setup:**
  - One `ALimenSaveableHintsManager` in the level, with its `HintClasses` set as for any `ALimenHintsManager`. Do not leave empty entries.
  - The handler below listed in `Config/DefaultLimen.ini`:
    ```ini
    [/Script/LimenGameSaves.LimenGameSavesDeveloperSettings]
    +SaveHandlers=/Script/MyGame.MyHintsSavesHandler
    ```

<!-- TODO: verify how HintClasses is configured on ALimenHintsManager and which further modules its header requires -->

## Minimal C++ Integration

The manager needs no code of its own. You add a handler that saves it. Replace `MYGAME_API` with your module's macro.

### 1. Include the Required Headers

```cpp
#include "GameplayManagers/LimenSaveableHintsManager.h"
#include "SaveGames/LimenSaveData.h"
#include "SavesHandlers/LimenSavesHandler.h"
```

### 2. Core Usage

```cpp
// MyHintsSavesHandler.h
#pragma once

#include "CoreMinimal.h"
#include "SaveGames/LimenSaveData.h"
#include "SavesHandlers/LimenSavesHandler.h"
#include "MyHintsSavesHandler.generated.h"

UCLASS()
class MYGAME_API UMyHintsSavesHandler : public ULimenSavesHandler
{
	GENERATED_BODY()

public:
	virtual bool SaveDataFrom(UWorld* World) override;
	virtual bool LoadDataTo(UWorld* World) override;

private:
	UPROPERTY(SaveGame)
	TArray<FActorSaveData> HintsManagerData;
};
```

```cpp
// MyHintsSavesHandler.cpp
#include "MyHintsSavesHandler.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameplayManagers/LimenSaveableHintsManager.h"

bool UMyHintsSavesHandler::SaveDataFrom(UWorld* World)
{
	if (!Super::SaveDataFrom(World)) { return false; }

	HintsManagerData.Reset();
	TActorIterator<ALimenSaveableHintsManager> It(World);
	if (It)
	{
		HintsManagerData.Emplace(*It);
	}

	return true;
}

bool UMyHintsSavesHandler::LoadDataTo(UWorld* World)
{
	if (!Super::LoadDataTo(World)) { return false; }

	TActorIterator<ALimenSaveableHintsManager> It(World);
	if (It && !HintsManagerData.IsEmpty())
	{
		HintsManagerData[0].LoadData(*It);
	}

	return true;
}
```

`LoadData` calls the manager's `PostDataLoaded`, which rebuilds the hints.

## Verification

1. Start play with at least two hints configured, dismiss one, and call `SaveCurrentGame`.
2. Call `ScheduleGameLoadOnMapChange()` and reopen the level.
3. Only the hint you did not dismiss should return.

## Common Pitfalls

* **No handler, no persistence.** Placing the manager alone saves nothing.
* **Saving before loading.** After map travel the manager starts with all configured hints. A save made before the load is applied overwrites earlier dismissals. See [Saveable Hints](limen-game-saves-system-saveable-hints.md#limitations-edge-cases).
* **Renamed or removed hint classes** are skipped on load with a `LogLimen` warning.
* **Dismiss, then save.** A dismissal that was not saved is undone by loading.
* **Other levels.** Each save builds a new payload, so hint state for a level that is not loaded is not carried over by this handler.

## Next Steps

* [Architecture: Saveable Hints](limen-game-saves-system-saveable-hints.md)
* [`ALimenSaveableHintsManager` API Reference](limen-game-saves-api-alimen-saveable-hints-manager.md)
* [Quick Start: Save Handlers](limen-game-saves-quickstart-save-handlers.md)
