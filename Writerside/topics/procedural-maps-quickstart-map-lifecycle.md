# Map Lifecycle

This guide writes a builder that loads a map, spawns one actor per generated room, and removes them again.

## Prerequisites

- **Plugin:** `LimenProceduralGeneration` (and its dependency `LimenCore`) enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "ProceduralMaps"
  });
  ```
- **Required Setup:**
  - The classes from the [Map Generation quick start](procedural-maps-quickstart-map-generation.md).
  - A `MyDungeonParameters` data asset.
  - A Blueprint of the builder below, with one entry in **Map Collections** named `Dungeons` that contains the asset.
  - A simple actor Blueprint to use as a room. It needs a root component so it can be placed.

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "MapBuilders/LimenProceduralMapBuilder.h"
```

This header also includes the algorithm, manager, map, and parameters headers.

### 2. Define the Builder

`MyDungeonBuilder.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "MapBuilders/LimenProceduralMapBuilder.h"
#include "MyDungeonBuilder.generated.h"

UCLASS(Blueprintable)
class AMyDungeonBuilder : public ALimenProceduralMapBuilder
{
	GENERATED_BODY()

public:
	void ReleaseDungeon(const FGuid& MapId);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	virtual void StartBuildingMap(const FGuid& MapId, const FMapBuildCallback& FinishCallback) override;
	virtual void StartDestroyingMap(const FGuid& MapId, const FMapBuildCallback& FinishCallback) override;

	void HandleMapLoaded(const FGuid& MapId);
	void HandleMapBuilt(const FGuid& MapId);
	void HandleMapLoadFailed(const FGuid& MapId);
	void DestroyRooms(const FGuid& MapId);

	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TSubclassOf<AActor> RoomClass;

	TMap<FGuid, TArray<TWeakObjectPtr<AActor>>> SpawnedRooms;
};
```

### 3. Core Usage

`MyDungeonBuilder.cpp`:

```cpp
#include "MyDungeonBuilder.h"

#include "Engine/World.h"
#include "MyDungeonGeneration.h"

void AMyDungeonBuilder::BeginPlay()
{
	Super::BeginPlay();

	GetOnMapFinishLoad().AddUObject(this, &AMyDungeonBuilder::HandleMapLoaded);
	GetOnMapFinishBuild().AddUObject(this, &AMyDungeonBuilder::HandleMapBuilt);
	// Bind before LoadMap: a failure can be reported before it returns.
	GetOnMapLoadFailed().AddUObject(this, &AMyDungeonBuilder::HandleMapLoadFailed);

	// A missing group or index raises no delegate.
	if (!DoesMapExist(TEXT("Dungeons"), 0))
	{
		UE_LOG(LogTemp, Error, TEXT("Dungeon map is not registered"));
		return;
	}

	LoadMap(TEXT("Dungeons"), 0);
}

void AMyDungeonBuilder::HandleMapLoadFailed(const FGuid& MapId)
{
	UE_LOG(LogTemp, Error, TEXT("Dungeon %s failed to load"), *MapId.ToString());
}

void AMyDungeonBuilder::HandleMapLoaded(const FGuid& MapId)
{
	BuildMap(MapId);
}

void AMyDungeonBuilder::HandleMapBuilt(const FGuid& MapId)
{
	UE_LOG(LogTemp, Log, TEXT("Dungeon built. Total builds: %d"), GetMapsBuilt());
}

void AMyDungeonBuilder::StartBuildingMap(const FGuid& MapId, const FMapBuildCallback& FinishCallback)
{
	UMyDungeonMap* Map = GetMapData<UMyDungeonMap>(MapId);
	if (!Map || !RoomClass)
	{
		FinishCallback(false, nullptr);
		return;
	}

	TArray<TWeakObjectPtr<AActor>>& Rooms = SpawnedRooms.FindOrAdd(MapId);
	for (const FIntPoint& Room : Map->Rooms)
	{
		const FVector Location(Room.X * 1000.0, Room.Y * 1000.0, 0.0);
		AActor* Actor = GetWorld()->SpawnActor<AActor>(RoomClass, Location, FRotator::ZeroRotator);
		if (!Actor)
		{
			// The builder does not clean up after a failed build.
			DestroyRooms(MapId);
			FinishCallback(false, nullptr);
			return;
		}
		Rooms.Add(Actor);
	}

	FinishCallback(true, Map);
}

void AMyDungeonBuilder::StartDestroyingMap(const FGuid& MapId, const FMapBuildCallback& FinishCallback)
{
	DestroyRooms(MapId);
	FinishCallback(true, GetMapData(MapId));
}

void AMyDungeonBuilder::ReleaseDungeon(const FGuid& MapId)
{
	// UnloadMap works right after DestroyMap only because StartDestroyingMap finishes immediately.
	// With a deferred callback, call UnloadMap from OnMapFinishDestroy instead.
	DestroyMap(MapId);
	UnloadMap(MapId);
}

void AMyDungeonBuilder::DestroyRooms(const FGuid& MapId)
{
	if (const TArray<TWeakObjectPtr<AActor>>* Rooms = SpawnedRooms.Find(MapId))
	{
		for (const TWeakObjectPtr<AActor>& Room : *Rooms)
		{
			if (Room.IsValid())
			{
				Room->Destroy();
			}
		}
	}
	SpawnedRooms.Remove(MapId);
}

void AMyDungeonBuilder::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The base EndPlay does not call StartDestroyingMap.
	TArray<FGuid> MapIds;
	SpawnedRooms.GetKeys(MapIds);
	for (const FGuid& MapId : MapIds)
	{
		DestroyRooms(MapId);
	}

	// BeginPlay can run again, so do not leave the listeners bound.
	GetOnMapFinishLoad().RemoveAll(this);
	GetOnMapFinishBuild().RemoveAll(this);
	GetOnMapLoadFailed().RemoveAll(this);

	Super::EndPlay(EndPlayReason);
}
```

## Verification

1. Create a Blueprint from `AMyDungeonBuilder`, set **Room Class** and **Map Collections**, and place one instance in a level.
2. Start Play In Editor. The log should show `Dungeon built. Total builds: 1`, and eight room actors should appear.
3. Call `ReleaseDungeon` with the map id, for example the one passed to `HandleMapBuilt`. The rooms should disappear, and `IsMapLoaded` should return `false`.
4. Run the module tests with `Automation RunTests Limen.ProceduralGeneration.Maps` to check the lifecycle on your engine build.

## Common Pitfalls

- **Forgetting the completion callback.** Every path through `StartBuildingMap` and `StartDestroyingMap` must call it, or the map stays busy.
- **Building right after `LoadMap`.** Generation is asynchronous, so `BuildMap` is ignored until `OnMapFinishLoad`.
- **Waiting for a build or destroy failure delegate.** There is none. Only load failures are broadcast.
- **Binding `OnMapLoadFailed` after `LoadMap`.** The failure may already have been reported.
- **Leaving content behind.** Clean up in `EndPlay` and after partial build failures.
- **Placing two builders of the same class.** A builder that finds another of its class is destroyed.
- **Reusing a group name.** Only the first group with that name is used.
- **Skipping `Super` in a lifecycle hook.** For example, without `Super::MapFinishBuild` the map is never marked built.

## Next Steps

* [Architecture: Map Lifecycle](procedural-maps-system-map-lifecycle.md)
* [`ALimenProceduralMapBuilder` API Reference](procedural-maps-api-alimen-procedural-map-builder.md)
* [Quick Start: Map Manager](procedural-maps-quickstart-map-manager.md)
