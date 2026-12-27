# Save Handlers

## Prerequisites

- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add the modules to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenGameSaves", "LimenSaveSystem" });
  ```
- **Required Setup:** Add the handler to **Project Settings > Game > Limen - Game Saves > Save Handlers**, or to `Config/DefaultLimen.ini`:
  ```ini
  [/Script/LimenGameSaves.LimenGameSavesDeveloperSettings]
  +SaveHandlers=/Script/MyGame.MyPickupSavesHandler
  ```

## Minimal C++ Integration

The example persists a flag and the transform of every pickup placed in a level. Replace `MYGAME_API` with your module's macro.

### 1. Include the Required Headers

```cpp
#include "Interfaces/LimenSaveObjectInterface.h" // Saveable actors
#include "SaveGames/LimenSaveData.h"              // FActorSaveData
#include "SavesHandlers/LimenSavesHandler.h"      // Handler base class
```

### 2. Core Usage

First, make an actor saveable:

```cpp
// MyPickup.h
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "Interfaces/LimenSaveObjectInterface.h"
#include "MyPickup.generated.h"

UCLASS()
class MYGAME_API AMyPickup : public AActor, public ILimenSaveObjectInterface
{
	GENERATED_BODY()

public:
	AMyPickup()
	{
		RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
	bool bCollected = false;

	virtual bool ShouldSaveData() const override { return true; }
	virtual bool ShouldLoadData() const override { return true; }
	virtual FName GetUniqueDeterministicId() const override { return GetFName(); }

	virtual void PreDataSaved() override {}
	virtual void PostDataSaved() override {}
	virtual void PreDataLoaded() override {}

	virtual void PostDataLoaded() override
	{
		SetActorHiddenInGame(bCollected);
		SetActorEnableCollision(!bCollected);
	}
};
```

The ID must be the same in every session. The object name is stable for actors placed in a level, but not for actors spawned at runtime.

Next, declare the handler:

```cpp
// MyPickupSavesHandler.h
#pragma once

#include "CoreMinimal.h"
#include "SaveGames/LimenSaveData.h"
#include "SavesHandlers/LimenSavesHandler.h"
#include "MyPickupSavesHandler.generated.h"

UCLASS()
class MYGAME_API UMyPickupSavesHandler : public ULimenSavesHandler
{
	GENERATED_BODY()

public:
	virtual bool SaveDataFrom(UWorld* World) override;
	virtual bool LoadDataTo(UWorld* World) override;

private:
	UPROPERTY(SaveGame)
	TArray<FActorSaveData> PickupData;
};
```

Then capture and restore the data:

```cpp
// MyPickupSavesHandler.cpp
#include "MyPickupSavesHandler.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "MyPickup.h"

bool UMyPickupSavesHandler::SaveDataFrom(UWorld* World)
{
	if (!Super::SaveDataFrom(World)) { return false; }

	PickupData.Reset();
	for (TActorIterator<AMyPickup> It(World); It; ++It)
	{
		if (It->ShouldSaveData()) { PickupData.Emplace(*It); }
	}

	return !DoesListContainDuplicatedDeterministicIds(PickupData);
}

bool UMyPickupSavesHandler::LoadDataTo(UWorld* World)
{
	if (!Super::LoadDataTo(World)) { return false; }

	for (FActorSaveData& Record : PickupData)
	{
		for (TActorIterator<AMyPickup> It(World); It; ++It)
		{
			if (It->ShouldLoadData() && It->GetUniqueDeterministicId() == Record.GetDeterministicId())
			{
				It->SetActorTransform(Record.GetActorTransform());
				Record.LoadData(*It);
				break;
			}
		}
	}

	return true;
}
```

A pickup with no matching record keeps its level defaults. For actors spawned at runtime, spawn them from `Record.GetActorClass()` and `Record.GetActorTransform()` before calling `Record.LoadData`.

## Verification

1. Place two pickups in a level, set `bCollected` on one during play, and call `SaveCurrentGame`.
2. Change the flag, then call `LoadCurrentGame`. The saved value returns, `PostDataLoaded` updates visibility, and `OnGameDataLoaded` fires.
3. A `Duplicate DeterministicId found` error means two actors return the same ID and the save was rejected.

## Common Pitfalls

* **Missing `SaveGame` specifier.** The handler's arrays and the actor's members are persisted only when marked `SaveGame`.
* **Handler not registered.** An unlisted handler is never run. A listed class that cannot be loaded makes every save fail.
* **Returning `false` for "nothing to do".** It fails the whole operation. Return `true` when there are simply no actors.
* **Using `GetWorld()` in handler callbacks.** It is not set when `PostDataLoaded` runs on the handler. Do world work in `LoadDataTo`.
* **Keeping a handler around.** It is destroyed as soon as it has finished, so do not start timers or async work on it.
* **Skipping `Super`.** `GetWorld()` then raises an `ensure` and returns `nullptr`.
* **Renaming a handler class** breaks existing saves unless you add a core redirect.

<!-- TODO: verify that core redirects apply to the handler class path stored in FObjectSaveData -->

## Next Steps

* [Architecture: Save Handlers](limen-game-saves-system-save-handlers.md)
* [`ULimenSavesHandler` API Reference](limen-game-saves-api-ulimen-saves-handler.md)
* [Quick Start: Game Save Subsystem](limen-game-saves-quickstart-save-subsystem.md)
