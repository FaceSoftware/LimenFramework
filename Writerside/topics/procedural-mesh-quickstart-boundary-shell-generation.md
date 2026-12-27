# Boundary Shell Generation

## Prerequisites
- **Plugin:** `LimenProceduralGeneration` enabled in your `.uproject` or `.uplugin`. It depends on `LimenCore`.
- **Module Dependency:** Add `"ProceduralMesh"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`, alongside the engine modules your own code uses:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "ProceduralMesh"
  });
  ```
- **Required Setup:** A static mesh assigned to the component. No Project Settings, Data Assets, Gameplay Tags, or INI entries are needed.

## Minimal C++ Integration

The generation parameters are protected, so the example configures them from a small subclass. Replace `YOURGAME_API` with your module's export macro.

### 1. Declare the Component
```cpp
// ShellExampleComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/LimenMeshInstanceBuilder.h"
#include "ShellExampleComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class YOURGAME_API UShellExampleComponent : public ULimenMeshInstanceBuilder
{
	GENERATED_BODY()

public:
	// Both corners are in component space.
	void ConfigureShell(const FVector& MinCorner, const FVector& MaxCorner)
	{
		GenerationParams.Origin = MinCorner;
		GenerationParams.Length = MaxCorner;
	}
};
```

### 2. Declare the Actor
```cpp
// ShellExample.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShellExample.generated.h"

class UShellExampleComponent;

UCLASS()
class YOURGAME_API AShellExample : public AActor
{
	GENERATED_BODY()

public:
	AShellExample();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Generation")
	TObjectPtr<UShellExampleComponent> Shell;
};
```

### 3. Core Usage
```cpp
// ShellExample.cpp
#include "ShellExample.h"

#include "Engine/StaticMesh.h"
#include "ShellExampleComponent.h"
#include "UObject/ConstructorHelpers.h"

AShellExample::AShellExample()
{
	Shell = CreateDefaultSubobject<UShellExampleComponent>(TEXT("Shell"));
	SetRootComponent(Shell);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Shell->SetStaticMesh(Cube.Object);
	}
}

void AShellExample::BeginPlay()
{
	Super::BeginPlay();

	Shell->ConfigureShell(FVector::ZeroVector, FVector(500.f, 500.f, 300.f));
	Shell->StartSpawningInstances();

	UE_LOG(LogTemp, Log, TEXT("Shell instances: %d"), Shell->GetInstanceCount());
}
```

### Editor and Blueprint

1. Add a **Limen Mesh Instance Builder** component to an actor.
2. Assign a **Static Mesh**.
3. Under **Generation Parameters**, set **Origin** to the minimum corner and **Length** to the maximum corner.
4. Press **Start Spawning Instances** in the Details panel, or call the node of the same name from Blueprint. The function is in the **Limen > Random Mesh Instance** category, even on the shell builder.

Blueprint can trigger generation, but it cannot read or write the generation parameters.

## Verification

1. Place one `AShellExample` in a level and press Play.
2. The log shows `Shell instances: 66`. The 100-unit cube gives a 5 × 5 × 3 grid: 75 cells minus 9 interior cells.
3. The cube pivot is at its center, so the shell spans from -50 to 450 on X and Y, and from -50 to 250 on Z, relative to the actor.
4. Run the automation tests filtered on `Limen.ProceduralGeneration.Mesh`.

## Common Pitfalls

- **Nothing appears at BeginPlay.** The component never generates by itself. Call `StartSpawningInstances()`.
- **`Length` is a corner.** With `Origin` at `(100,100,0)`, a 500-wide box needs `Length.X = 600`, not `500`.
- **Default volume is empty.** `Origin` and `Length` are both zero until you set them.
- **Every axis needs size.** A volume with zero height generates nothing and clears the previous shell.
- **No mesh, no change.** Without a static mesh the call returns early and keeps any existing instances.
- **`MeshOffset` moves the grid.** It adds a gap between cells and also shifts the first cell away from `Origin`.
- **Large volumes.** Small meshes in large boxes create many cells, and the build blocks the calling thread.
- **Multiplayer.** Instances are not replicated. Run the generation on each machine that needs to see them.

## Next Steps
* [Architecture: Boundary Shell Generation](procedural-mesh-system-boundary-shell-generation.md)
* [`ULimenMeshInstanceBuilder` API Reference](procedural-mesh-api-ulimen-mesh-instance-builder.md)
* [Quick Start: Random Mesh Scattering](procedural-mesh-quickstart-random-mesh-scattering.md)
* [Module Overview](procedural-mesh-overview.md)
