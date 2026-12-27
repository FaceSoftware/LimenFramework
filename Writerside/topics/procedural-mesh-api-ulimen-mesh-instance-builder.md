# ULimenMeshInstanceBuilder

| | |
| :--- | :--- |
| **Module** | `ProceduralMesh` |
| **Header** | `#include "Components/LimenMeshInstanceBuilder.h"` |
| **Inherits** | `UInstancedStaticMeshComponent` |
| **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenMeshInstanceBuilder` is a spawnable instanced-mesh component that places copies of its assigned static mesh on the boundary cells of a three-dimensional grid. It owns the generated instances through its `UInstancedStaticMeshComponent` base; it does not create mesh geometry or spawn instances automatically at play start.

Use this component when the desired output is a hollow shell around a configured volume. Configure the generation corners and offsets, assign a static mesh, and explicitly call `StartSpawningInstances()` (or use its editor/Blueprint entry point). `ULimenRandomMeshInstance` subclasses it and replaces the placement and spawning strategy for randomized scattering.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `GenerationParams` | `FGenerationParameters` | Struct member defaults (`Origin`, `Length`, and offsets are zero; `bRandomOffset` is false) | `EditAnywhere`, `Category="Generation Parameters"` | Protected configuration used to create the volume bounds and determine grid spacing and per-axis point offsets. See [FGenerationParameters](procedural-mesh-api-f-generation-parameters.md). |
| `InstanceAreaBoundingBox` | `FBox` | Not explicitly initialized; assigned when spawning starts | Protected C++ member; not a `UPROPERTY` | Bounds currently used for point placement. `StartSpawningInstances()` replaces it with an `FBox` built from `GenerationParams.Origin` and `GenerationParams.Length`. |

## Functions

### `ULimenMeshInstanceBuilder`

```cpp
ULimenMeshInstanceBuilder();
```

* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Disables component ticking by setting `PrimaryComponentTick.bCanEverTick` to false. It does not generate instances.

### `BeginPlay`

```cpp
virtual void BeginPlay() override;
```

* **Specifiers:** `UActorComponent` lifecycle override; C++ only
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Calls `Super::BeginPlay()` only. The commented-out generation call is inactive, so beginning play does not populate the component.

### `StartSpawningInstances`

```cpp
virtual void StartSpawningInstances();
```

* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Random Mesh Instance", CallInEditor)`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Returns immediately if the component has no static mesh, leaving the current bounds and instances untouched. Otherwise, builds `InstanceAreaBoundingBox` from `GenerationParams.Origin` and `.Length`, then calls the virtual `SpawnInstances()` implementation.

### `CalculatePoints`

```cpp
virtual TArray<FVector> CalculatePoints() const;
```

* **Specifiers:** Private virtual C++ method
* **Parameters:** None.
* **Returns:** Positions for boundary cells, or an empty array when the static mesh is missing, the generation box is invalid or has NaN corners, the mesh bounds are invalid, or a computed dimension is non-positive or NaN. The implementation does not separately test the mesh-bound corners for NaN; invalid computed dimensions are rejected by the subsequent checks.
* **Behavior:** Computes the volume dimensions and the static mesh's bounding-box dimensions plus the vector returned by `GenerationParams.GetMaxOffset()`. It rounds each dimension-to-spacing ratio up to an integer grid count. The nested loops request X offsets once per X index, Y offsets once per X/Y index pair, and Z offsets once per X/Y/Z index combination. They emit a point only when at least one coordinate lies on the outermost grid index; interior cells are omitted. Each emitted coordinate is `InstanceAreaBoundingBox.Min + index * spacing + offset` on its axis. Offset requests happen before the boundary check, so random-offset mode also consumes stream values for positions later omitted from the shell.

### `SpawnInstances`

```cpp
virtual void SpawnInstances();
```

* **Specifiers:** Private virtual C++ method
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Calls `CalculatePoints()`, builds a zero-rotation/unit-scale transform for each point and composes it with the component transform. It then clears the old instances, resets the private `InstanceIndices` array, and calls `AddInstances(Transforms, true, true)` to add the new transforms in world space while retaining the returned instance indices.

## Lifecycle & Usage Notes

The component is a `UInstancedStaticMeshComponent`, so its inherited static-mesh assignment and instance storage are the resources used by generation. Set the mesh and parameters before calling `StartSpawningInstances()`; there is no automatic regeneration when a property changes. A missing mesh at the public entry point is a no-op, while invalid geometry discovered during point calculation produces an empty set that replaces the old instances because `SpawnInstances()` clears before adding.

Generation is synchronous in the calling context. Tick is disabled, and the implementation does not schedule background work. The private `InstanceIndices` member stores the indices returned by the most recent shell build.

## Related

* [Boundary Shell Generation](procedural-mesh-system-boundary-shell-generation.md)
* [Quick Start: Boundary Shell Generation](procedural-mesh-quickstart-boundary-shell-generation.md)
* [FGenerationParameters API](procedural-mesh-api-f-generation-parameters.md)
* [ULimenRandomMeshInstance API](procedural-mesh-api-ulimen-random-mesh-instance.md)