# Game Save Subsystem

## Prerequisites

- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add the modules to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenGameSaves", "LimenSaveSystem" });
  ```
- **Required Setup:** At least one [save handler](limen-game-saves-quickstart-save-handlers.md) listed in Project Settings. Without one, only the level index is saved. In `Config/DefaultLimen.ini`:
  ```ini
  [/Script/LimenGameSaves.LimenGameSavesDeveloperSettings]
  +SaveHandlers=/Script/MyGame.MyPickupSavesHandler
  ```

`MyPickupSavesHandler` is the handler built in the Save Handlers Quick Start. Replace `MyGame` with your module name.

## Minimal C++ Integration

The example actor saves, loads, travels, and reports the save state. Replace `MYGAME_API` with your module's macro.

### 1. Include the Required Headers

```cpp
#include "SaveData/LimenGameSaveData.h"
#include "Subsystems/LimenGameSaveSubsystem.h"
#include "Subsystems/LimenSaveSubsystem.h" // ESaveState
```

### 2. Core Usage

```cpp
// MySaveTerminal.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MySaveTerminal.generated.h"

enum class ESaveState : uint8;
class ULimenGameSaveSubsystem;

UCLASS()
class MYGAME_API AMySaveTerminal : public AActor
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	void Save();

	UFUNCTION(BlueprintCallable)
	void Load();

	UFUNCTION(BlueprintCallable)
	void TravelAndLoad(FName LevelName);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleSaveState(ESaveState SaveState);

	void HandleDataLoaded();

	ULimenGameSaveSubsystem* GetSaves() const;
};
```

```cpp
// MySaveTerminal.cpp
#include "MySaveTerminal.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "SaveData/LimenGameSaveData.h"
#include "Subsystems/LimenGameSaveSubsystem.h"
#include "Subsystems/LimenSaveSubsystem.h"

ULimenGameSaveSubsystem* AMySaveTerminal::GetSaves() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<ULimenGameSaveSubsystem>() : nullptr;
}

void AMySaveTerminal::BeginPlay()
{
	Super::BeginPlay();

	if (ULimenGameSaveSubsystem* Saves = GetSaves())
	{
		Saves->OnGameSaveStateChanged.AddDynamic(this, &AMySaveTerminal::HandleSaveState);
		Saves->OnGameDataLoaded.AddUObject(this, &AMySaveTerminal::HandleDataLoaded);
	}
}

void AMySaveTerminal::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ULimenGameSaveSubsystem* Saves = GetSaves())
	{
		Saves->OnGameSaveStateChanged.RemoveDynamic(this, &AMySaveTerminal::HandleSaveState);
		Saves->OnGameDataLoaded.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void AMySaveTerminal::Save()
{
	if (ULimenGameSaveSubsystem* Saves = GetSaves())
	{
		Saves->SaveCurrentGame(GetWorld());
	}
}

void AMySaveTerminal::Load()
{
	ULimenGameSaveSubsystem* Saves = GetSaves();
	// Loading with no file would create a new save, so check first.
	if (Saves && Saves->DoesSavedDataExist())
	{
		Saves->LoadCurrentGame(GetWorld());
	}
}

void AMySaveTerminal::TravelAndLoad(FName LevelName)
{
	ULimenGameSaveSubsystem* Saves = GetSaves();
	if (Saves && Saves->DoesSavedDataExist())
	{
		// Loads once the next world begins play.
		Saves->ScheduleGameLoadOnMapChange();
		UGameplayStatics::OpenLevel(this, LevelName);
	}
}

void AMySaveTerminal::HandleSaveState(ESaveState SaveState)
{
	if (SaveState == ESaveState::SavingComplete)
	{
		UE_LOG(LogTemp, Log, TEXT("Game saved."));
	}
	else if (SaveState == ESaveState::SavingFailed)
	{
		UE_LOG(LogTemp, Warning, TEXT("Game save failed."));
	}
}

void AMySaveTerminal::HandleDataLoaded()
{
	const ULimenGameSaveSubsystem* Saves = GetSaves();
	if (const ULimenGameSaveData* Data = Saves ? Saves->GetCurrentGameSaveData() : nullptr)
	{
		UE_LOG(LogTemp, Log, TEXT("Game restored. Saved level index: %d"), Data->GameLevelIndex);
	}
}
```

## Verification

1. Place `AMySaveTerminal` in a level and call `Save`. The log shows `Game saved.`, and `Saved/SaveGames/GameSaves/GameSlot01.sav` exists.
2. Change the saved gameplay state and call `Load`. The state returns and the log shows `Game restored.`.
3. Call `TravelAndLoad`. `Game restored.` appears after the new level begins play, provided a terminal in that level has bound the delegates.

## Common Pitfalls

* **`SaveCurrentGame(nullptr)` does not compile.** The `UObject*` and `UWorld*` overloads are ambiguous. Pass `GetWorld()`, or `static_cast<UWorld*>(nullptr)`.
* **Auto-load is for PIE only.** `bAutoLoadGameOnBeginPlay` does nothing in standalone or packaged games. Call `ScheduleGameLoadOnMapChange()` before travel.
* **PIE auto-load with no save file** writes a new save from the first world.
* **Manual load can cancel a scheduled load.** With auto-load off, a successful `LoadCurrentGame` clears the pending flag.
* **`LoadingComplete` is too early** for reading restored gameplay state. Use `OnGameDataLoaded`.
* **No notification when busy.** A save or load requested during a pending operation is dropped.
* **Loading does not change level.** `GameLevelIndex` is stored for your game to use.
* **Initial load events are missed.** The subsystem reads the file during `Initialize`, before you can bind.

## Next Steps

* [Architecture: Game Save Subsystem](limen-game-saves-system-save-subsystem.md)
* [`ULimenGameSaveSubsystem` API Reference](limen-game-saves-api-ulimen-game-save-subsystem.md)
* [Quick Start: Save Handlers](limen-game-saves-quickstart-save-handlers.md)
