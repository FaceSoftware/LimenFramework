# Map Generation

This guide defines a parameters asset, a map data class and an algorithm, then generates a map directly. The [Map Lifecycle](procedural-maps-quickstart-map-lifecycle.md) quick start reuses these classes.

## Prerequisites

- **Plugin:** `LimenProceduralGeneration` (and its dependency `LimenCore`) enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "ProceduralMaps"
  });
  ```
- **Required Setup:** A data asset of your own parameters class. An asset of the base `UProceduralMapParameters` class cannot generate a map.

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "DataAssets/ProceduralMapParameters.h"
#include "MapBuildAlgorithms/LimenMapAlgorithm.h"
#include "Maps/LimenProceduralMap.h"
```

### 2. Define the Data, Algorithm and Parameters

`MyDungeonGeneration.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "DataAssets/ProceduralMapParameters.h"
#include "MapBuildAlgorithms/LimenMapAlgorithm.h"
#include "Maps/LimenProceduralMap.h"
#include "MyDungeonGeneration.generated.h"

UCLASS()
class UMyDungeonMap : public ULimenProceduralMap
{
	GENERATED_BODY()

public:
	TArray<FIntPoint> Rooms;
};

UCLASS()
class UMyDungeonAlgorithm : public ULimenMapAlgorithm
{
	GENERATED_BODY()

public:
	virtual TSubclassOf<ULimenProceduralMap> GetGeneratedMapClass() const override;

protected:
	virtual void GenerateMap(const UProceduralMapParameters* MapParameters, ULimenProceduralMap* OutGeneratedMap) override;
};

UCLASS()
class UMyDungeonParameters : public UProceduralMapParameters
{
	GENERATED_BODY()

public:
	virtual TSubclassOf<ULimenMapAlgorithm> GetGenerationAlgorithm() const override;

	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	int32 Seed = 12345;

	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	int32 RoomCount = 8;
};
```

`MyDungeonGeneration.cpp`:

```cpp
#include "MyDungeonGeneration.h"

TSubclassOf<ULimenProceduralMap> UMyDungeonAlgorithm::GetGeneratedMapClass() const
{
	return UMyDungeonMap::StaticClass();
}

void UMyDungeonAlgorithm::GenerateMap(const UProceduralMapParameters* MapParameters, ULimenProceduralMap* OutGeneratedMap)
{
	// Runs on a worker thread for asynchronous requests: no world or actor access here.
	const UMyDungeonParameters* Settings = CastChecked<UMyDungeonParameters>(MapParameters);
	UMyDungeonMap* Map = CastChecked<UMyDungeonMap>(OutGeneratedMap);

	FRandomStream Random(Settings->Seed);
	for (int32 Index = 0; Index < Settings->RoomCount && !IsCancellationRequested(); ++Index)
	{
		Map->Rooms.Add(FIntPoint(Index, Random.RandRange(-4, 4)));
	}
}

TSubclassOf<ULimenMapAlgorithm> UMyDungeonParameters::GetGenerationAlgorithm() const
{
	return UMyDungeonAlgorithm::StaticClass();
}
```

### 3. Core Usage

`MyDungeonPreview.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyDungeonGeneration.h"
#include "MyDungeonPreview.generated.h"

UCLASS()
class AMyDungeonPreview : public AActor
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleGenerated(bool bSuccess, const FGuid& MapId, ULimenProceduralMap* Map);

	UPROPERTY(EditAnywhere, Category = "Dungeon")
	TObjectPtr<UMyDungeonParameters> Parameters;

	// Strong references: without them garbage collection cancels the request or frees the result.
	UPROPERTY(Transient)
	TObjectPtr<UMyDungeonAlgorithm> Algorithm;

	UPROPERTY(Transient)
	TObjectPtr<UMyDungeonMap> Result;
};
```

`MyDungeonPreview.cpp`:

```cpp
#include "MyDungeonPreview.h"

void AMyDungeonPreview::BeginPlay()
{
	Super::BeginPlay();

	Algorithm = NewObject<UMyDungeonAlgorithm>(this);

	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindUObject(this, &AMyDungeonPreview::HandleGenerated);
	Algorithm->CreateMap(FGuid::NewGuid(), Parameters.Get(), Callback);
}

void AMyDungeonPreview::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Algorithm)
	{
		// Blocks until the worker has stopped.
		Algorithm->CancelGeneration();
	}
	Super::EndPlay(EndPlayReason);
}

void AMyDungeonPreview::HandleGenerated(bool bSuccess, const FGuid& MapId, ULimenProceduralMap* Map)
{
	if (!bSuccess)
	{
		UE_LOG(LogTemp, Warning, TEXT("Dungeon %s failed to generate"), *MapId.ToString());
		return;
	}

	Result = Cast<UMyDungeonMap>(Map);
	UE_LOG(LogTemp, Log, TEXT("Dungeon generated with %d rooms"), Result->Rooms.Num());
}
```

### Synchronous Alternative

For tools and tests, generate on the game thread instead:

```cpp
// Returns nullptr on failure. Keep a strong reference to the result.
Result = Algorithm->CreateMap<UMyDungeonMap>(FGuid::NewGuid(), Parameters.Get());
```

## Verification

1. Create a data asset of class `MyDungeonParameters`.
2. Place `AMyDungeonPreview` in a level and assign the asset to **Parameters**.
3. Start Play In Editor. The output log should show `Dungeon generated with 8 rooms`.
4. Clear **Parameters** and play again. The warning `failed to generate` should appear on the following tick.
5. Run the module tests with `Automation RunTests Limen.ProceduralGeneration.Algorithm` to check the threading behavior on your engine build.

## Common Pitfalls

- **Using the base parameters asset.** It selects the base algorithm, which is always rejected.
- **Not keeping the algorithm referenced.** A local `NewObject` pointer can be garbage collected, and the callback then never runs.
- **Not storing the map.** After the callback returns, the algorithm no longer holds it.
- **Reusing one algorithm for parallel requests.** Each call cancels the one before it, and the cancelled callback is never called.
- **Expecting a failure during `CreateMap`.** The asynchronous overload reports it on a later tick.
- **Long loops that ignore `IsCancellationRequested()`.** `CancelGeneration` and object destruction stall the game thread until the loop ends.

## Next Steps

* [Architecture: Map Generation](procedural-maps-system-map-generation.md)
* [`ULimenMapAlgorithm` API Reference](procedural-maps-api-ulimen-map-algorithm.md)
* [Quick Start: Map Lifecycle](procedural-maps-quickstart-map-lifecycle.md)
