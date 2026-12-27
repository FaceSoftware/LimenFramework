# Random Mesh Scattering

## Prerequisites
- **Plugin:** `LimenProceduralGeneration` enabled in your `.uproject` or `.uplugin`. It depends on `LimenCore`.
- **Module Dependency:** Add `"ProceduralMesh"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`, alongside the engine modules your own code uses:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "ProceduralMesh"
  });
  ```
- **Required Setup:** At least one static mesh in `StaticMeshes`. No Project Settings, Data Assets, Gameplay Tags, or INI entries are needed.

## Minimal C++ Integration

The configuration properties are protected, so the example sets them from a small subclass. Replace `YOURGAME_API` with your module's export macro.

### 1. Declare the Component
```cpp
// ScatterExampleComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/LimenRandomMeshInstance.h"
#include "ScatterExampleComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class YOURGAME_API UScatterExampleComponent : public ULimenRandomMeshInstance
{
	GENERATED_BODY()

public:
	// Both corners are in component space.
	void ConfigureScatter(const TArray<TSoftObjectPtr<UStaticMesh>>& Meshes,
		const FVector& MinCorner, const FVector& MaxCorner, const uint16 Count)
	{
		StaticMeshes = Meshes;
		GenerationParams.Origin = MinCorner;
		GenerationParams.Length = MaxCorner;
		NumberOfInstances = Count;

		// Random heading only, so instances stay upright.
		MinRotation = FRotator(0.f, 0.f, 0.f);
		MaxRotation = FRotator(0.f, 360.f, 0.f);

		MinScale = 0.5f;
		MaxScale = 1.5f;
	}
};
```

### 2. Declare the Actor
```cpp
// ScatterExample.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ScatterExample.generated.h"

class UScatterExampleComponent;

UCLASS()
class YOURGAME_API AScatterExample : public AActor
{
	GENERATED_BODY()

public:
	AScatterExample();

	// Assign in the Details panel.
	UPROPERTY(EditAnywhere, Category = "Generation")
	TArray<TSoftObjectPtr<UStaticMesh>> Meshes;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Generation")
	TObjectPtr<UScatterExampleComponent> Scatter;
};
```

### 3. Core Usage
```cpp
// ScatterExample.cpp
#include "ScatterExample.h"

#include "Engine/StaticMesh.h"
#include "ScatterExampleComponent.h"

AScatterExample::AScatterExample()
{
	Scatter = CreateDefaultSubobject<UScatterExampleComponent>(TEXT("Scatter"));
	SetRootComponent(Scatter);
}

void AScatterExample::BeginPlay()
{
	Super::BeginPlay();

	Scatter->ConfigureScatter(Meshes, FVector(-500.f, -500.f, 0.f), FVector(500.f, 500.f, 0.f), 200);
	Scatter->StartSpawningInstances();

	UE_LOG(LogTemp, Log, TEXT("Scattered instances: %d"), Scatter->GetInstanceCount());
}
```

The box has no height, so all instances are placed on a flat area at the actor's height.

### Editor and Blueprint

1. Add a **Limen Random Mesh Instance** component to an actor.
2. Under **Limen > Params**, add meshes to **Static Meshes** and set **Number Of Instances** and the rotation and scale ranges.
3. Under **Generation Parameters**, set **Origin** and **Length** to two opposite corners.
4. Press **Start Spawning Instances** in the Details panel, or call the node of the same name from Blueprint. The function is in the **Limen > Random Mesh Instance** category.

Blueprint can trigger a build, but it cannot read or write the configuration.

## Verification

1. Place one `AScatterExample` in a level, add at least one entry to **Meshes**, and press Play.
2. The log shows `Scattered instances: 200`, and the meshes appear inside a 1000 × 1000 area.
3. Check the Output Log for `LogLimenRandomMeshInstance` warnings. A warning means the chosen entry was unset or failed to load, and that build changed nothing.
4. Layouts depend on the state of the shared [random stream](limen-global-random-stream-system-random-stream.md). To reproduce one, control the stream's seed and the order of all draws.

## Common Pitfalls

- **Nothing appears at BeginPlay.** The component never generates by itself. Call `StartSpawningInstances()`.
- **Empty mesh list.** The call returns early. It neither spawns nor clears anything.
- **Empty array entry.** If an unset entry is chosen, the call logs a warning and keeps the previous mesh and instances. On a first build, that means zero instances.
- **All instances in one spot.** `Origin` and `Length` are both zero by default.
- **Only one instance.** `NumberOfInstances` defaults to `1`.
- **`Length` is a corner.** It is not the width of the area.
- **One mesh per build.** A second call clears the instances and may choose a different mesh.
- **Shared stream.** Other systems that draw from the global stream change the layout. If you seed it, do so in one central place.
- **Hitches.** An unloaded mesh is loaded synchronously during the call.
- **Multiplayer.** Instances are not replicated, and this module does not synchronize the stream between machines.

## Next Steps
* [Architecture: Random Mesh Scattering](procedural-mesh-system-random-mesh-scattering.md)
* [`ULimenRandomMeshInstance` API Reference](procedural-mesh-api-ulimen-random-mesh-instance.md)
* [Quick Start: Boundary Shell Generation](procedural-mesh-quickstart-boundary-shell-generation.md)
* [Module Overview](procedural-mesh-overview.md)
