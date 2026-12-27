# Map Manager

This guide adds a custom manager that reports entry and completion, and makes the builder remove the map when it is completed.

## Prerequisites

- **Plugin:** `LimenProceduralGeneration` (and its dependency `LimenCore`) enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "ProceduralMaps"
  });
  ```
- **Required Setup:** A working builder from the [Map Lifecycle quick start](procedural-maps-quickstart-map-lifecycle.md).

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "Managers/LimenProceduralMapManager.h"
```

### 2. Define the Manager

`MyDungeonManager.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Managers/LimenProceduralMapManager.h"
#include "MyDungeonManager.generated.h"

UCLASS()
class AMyDungeonManager : public ALimenProceduralMapManager
{
	GENERATED_BODY()

public:
	virtual void MapBuilt(ULimenProceduralMap* Map) override;

	// Call these from your triggers and objectives.
	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	void ReportEntered();

	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	void ReportCompleted();

	FGuid MapId;
};
```

`MyDungeonManager.cpp`:

```cpp
#include "MyDungeonManager.h"

#include "Maps/LimenProceduralMap.h"

void AMyDungeonManager::MapBuilt(ULimenProceduralMap* Map)
{
	Super::MapBuilt(Map);
	UE_LOG(LogTemp, Log, TEXT("Manager ready for map %s"), *MapId.ToString());
}

void AMyDungeonManager::ReportEntered()
{
	if (!HasEnteredMap())
	{
		NotifyMapEntered();
	}
}

void AMyDungeonManager::ReportCompleted()
{
	if (!HasCompletedMap())
	{
		NotifyMapComplete();
	}
}
```

### 3. Core Usage

Select the manager class in the parameters class. Add this inside `UMyDungeonParameters` in `MyDungeonGeneration.h`:

```cpp
public:
	virtual TSubclassOf<ALimenProceduralMapManager> GetManagerClass() const override;
```

Add to `MyDungeonGeneration.cpp`:

```cpp
#include "MyDungeonManager.h"

TSubclassOf<ALimenProceduralMapManager> UMyDungeonParameters::GetManagerClass() const
{
	return AMyDungeonManager::StaticClass();
}
```

Add these overrides to `AMyDungeonBuilder` in `MyDungeonBuilder.h`:

```cpp
protected:
	virtual void MapManagerCreated(const FGuid& MapId, ALimenProceduralMapManager* MapManager) override;
	virtual void MapEntered(const FGuid& MapId) override;
	virtual void MapComplete(const FGuid& MapId) override;
```

Add to `MyDungeonBuilder.cpp`:

```cpp
#include "MyDungeonManager.h"
#include "TimerManager.h"

void AMyDungeonBuilder::MapManagerCreated(const FGuid& MapId, ALimenProceduralMapManager* MapManager)
{
	Super::MapManagerCreated(MapId, MapManager);

	// The manager is not told its map id by the framework.
	if (AMyDungeonManager* DungeonManager = Cast<AMyDungeonManager>(MapManager))
	{
		DungeonManager->MapId = MapId;
	}
}

void AMyDungeonBuilder::MapEntered(const FGuid& MapId)
{
	Super::MapEntered(MapId);
	UE_LOG(LogTemp, Log, TEXT("Entered map %s"), *MapId.ToString());
}

void AMyDungeonBuilder::MapComplete(const FGuid& MapId)
{
	Super::MapComplete(MapId);
	UE_LOG(LogTemp, Log, TEXT("Completed map %s"), *MapId.ToString());

	// Defer so the manager is not destroyed while it is still broadcasting.
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, MapId]
	{
		ReleaseDungeon(MapId);
	}));
}
```

### Listening from Another System

Code that is not a builder subclass can bind to the manager once the map is built. In this fragment from a member function of your own `AMyQuestTracker`, `Builder` is an `ALimenProceduralMapBuilder*` and `HandleDungeonComplete` is a `void()` member function:

```cpp
Builder->GetOnMapFinishBuild().AddWeakLambda(this, [this, Builder](const FGuid& MapId)
{
	if (ALimenProceduralMapManager* Manager = Builder->GetMapManager(MapId))
	{
		Manager->GetMapCompleteDelegate().AddUObject(this, &AMyQuestTracker::HandleDungeonComplete);
	}
});
```

A rebuilt map gets a new manager, so bind again on each build, as this code does.

## Verification

1. Start Play In Editor and wait for the dungeon to be built. The log should show `Manager ready for map` with a non-zero id.
2. Call `ReportEntered`, for example from a trigger volume that finds the manager. The log should show `Entered map`.
3. Call `ReportCompleted`. The log should show `Completed map`, and the rooms should disappear on the next tick.

## Common Pitfalls

- **Reporting before the build finishes.** The builder is not listening yet, and with the guards above the event is not sent again.
- **Expecting Blueprint events.** Only the wrappers you declare are callable from Blueprint.
- **Relying on `GetMapBuilder` with several builders.** It returns the first match in the world.
- **Caching the manager across rebuilds.** The old actor is destroyed.
- **Expecting clients to be told.** Nothing is replicated.

## Next Steps

* [Architecture: Map Manager](procedural-maps-system-map-manager.md)
* [`ALimenProceduralMapManager` API Reference](procedural-maps-api-alimen-procedural-map-manager.md)
* [Module Overview](procedural-maps-overview.md)
