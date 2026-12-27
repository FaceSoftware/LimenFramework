# Dynamic Spawning

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenManagedSpawns"` and the modules its headers rely on to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "AIModule", "LimenCore", "LimenManagedSpawns" });
  ```
  `AIModule` is needed only for the Environment Query used in this example.
- **Environment Query:** an `EnvQuery` asset that returns locations, for example a ring or grid of points around the querier, projected on the navigation mesh.
- **Navigation:** a `NavMeshBoundsVolume` covering the spawn area, with a built navigation mesh, if your query uses it.

## Minimal C++ Integration

`ULimenDynamicSpawnerComponent` is abstract. This example subclasses it, picks locations with an Environment Query (the approach that replaces the deprecated `ULimenRangedDynamicSpawner`), and limits how many spawned actors are alive at once.

### 1. Include the Required Headers

```cpp
#include "Components/LimenDynamicSpawnerComponent.h"
#include "EnvironmentQuery/EnvQuery.h"
#include "EnvironmentQuery/EnvQueryManager.h"
```

### 2. Core Usage

`EnemySpawnerComponent.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Components/LimenDynamicSpawnerComponent.h"
#include "EnemySpawnerComponent.generated.h"

class UEnvQuery;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UEnemySpawnerComponent : public ULimenDynamicSpawnerComponent
{
	GENERATED_BODY()

public:
	UEnemySpawnerComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Destroys the current wave and starts a new one. */
	void RestartWave();

protected:
	virtual bool ShouldSpawn() override;
	virtual bool GetSpawnTransform(FTransform& OutTransform) override;

	UPROPERTY(EditDefaultsOnly, Category="Spawning")
	TObjectPtr<UEnvQuery> SpawnQuery;

	UPROPERTY(EditDefaultsOnly, Category="Spawning", meta=(ClampMin="1"))
	int32 MaxAlive = 3;
};
```

`EnemySpawnerComponent.cpp`:

```cpp
#include "EnemySpawnerComponent.h"

#include "EnvironmentQuery/EnvQuery.h"
#include "EnvironmentQuery/EnvQueryManager.h"
#include "GameFramework/Actor.h"

UEnemySpawnerComponent::UEnemySpawnerComponent()
{
	SpawnInterval = 2.0f;
	MaxSpawns = 10;
}

void UEnemySpawnerComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner()->HasAuthority() && IsActorSet())
	{
		StartTimer();
	}
}

void UEnemySpawnerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsTimerActive())
	{
		StopTimer();
	}

	Super::EndPlay(EndPlayReason);
}

void UEnemySpawnerComponent::RestartWave()
{
	if (!GetOwner()->HasAuthority() || !IsActorSet())
	{
		return;
	}

	DespawnAllActors();
	SpawnedActors.Reset(); // DespawnAllActors does not free cap slots.

	if (!IsTimerActive())
	{
		StartTimer();
	}
}

bool UEnemySpawnerComponent::ShouldSpawn()
{
	int32 Alive = 0;
	for (const TWeakObjectPtr<AActor>& Actor : SpawnedActors)
	{
		if (Actor.IsValid())
		{
			++Alive;
		}
	}

	// Returning false skips this firing; the timer keeps running.
	return Alive < MaxAlive;
}

bool UEnemySpawnerComponent::GetSpawnTransform(FTransform& OutTransform)
{
	UEnvQueryManager* QueryManager = UEnvQueryManager::GetCurrent(this);
	if (!SpawnQuery || !QueryManager)
	{
		return false;
	}

	const TSharedPtr<FEnvQueryResult> Result = QueryManager->RunInstantQuery(
		FEnvQueryRequest(SpawnQuery, GetOwner()), EEnvQueryRunMode::RandomBest25Pct);
	if (!Result.IsValid() || Result->Items.Num() == 0)
	{
		return false;
	}

	// Lift the actor off the ground; adjust the offset to suit the spawned class.
	OutTransform = FTransform(Result->GetItemAsLocation(0) + FVector(0.0, 0.0, 90.0));
	return true;
}
```

Then:

1. Create an actor Blueprint and add the `EnemySpawnerComponent` to it.
2. Select the component. Set **Class To Spawn** under **Limen**, and **Spawn Query** under **Spawning**.
3. Place the Blueprint in the level.

## Verification

- Play in the editor. One actor appears about every 2 seconds at a location returned by the query, until 3 are alive.
- Destroying one lets another spawn at a later firing.
- After 10 spawns in total no more appear. The timer stops on the following firing, and `IsTimerActive()` then returns `false`.
- Calling `RestartWave()` removes the actors and starts spawning again.

## Common Pitfalls

- **Nothing starts:** `StartTimer()` was never called, or **Class To Spawn** was empty at `BeginPlay`.
- **Nothing spawns:** `GetSpawnTransform` fails on every firing. Check that **Spawn Query** is set and returns locations.
- **Actors at the world origin:** `GetSpawnTransform` was not overridden, or the override returned `true` without setting `OutTransform`.
- **Cap not freed:** destroyed actors still count toward `MaxSpawns`. Clear `SpawnedActors` in your subclass to reuse the slots.
- **Assert on start or stop:** check `IsTimerActive()` before calling `StartTimer()` or `StopTimer()`.
- **Assert on spawn:** the class cannot be spawned, or a `GetSpawnParameters()` override allowed the spawn to be refused.
- **Characters that do not move:** set **Auto Possess AI** on the spawned pawn class so that spawned pawns receive a controller.

## Existing Ranged Spawners

`ULimenRangedDynamicSpawner` is deprecated but still functional, and C++ code that names it gets a deprecation warning. An existing subclass needs `MaxSpawnRange` set (the default is `0`), a navigation system in the world, and usually a `GetSpawnCenter()` override, because the default center is the world origin. Move such code to the pattern above.

## Next Steps

* [Architecture: Dynamic Spawning](limen-managed-spawns-system-dynamic-spawning.md)
* [`ULimenDynamicSpawnerComponent` API Reference](limen-managed-spawns-api-ulimen-dynamic-spawner-component.md)
* [Module Overview](limen-managed-spawns-overview.md)
