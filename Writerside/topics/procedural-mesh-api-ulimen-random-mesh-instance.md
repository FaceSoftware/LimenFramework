# ULimenRandomMeshInstance

| | |
| :--- | :--- |
| **Module** | `ProceduralMesh` |
| **Header** | `#include "Components/LimenRandomMeshInstance.h"` |
| **Inherits** | `ULimenMeshInstanceBuilder` |
| **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenRandomMeshInstance` is a spawnable instanced-mesh component for scattering a fixed number of instances throughout the generation box. It inherits the generation parameters and explicit spawn entry point from `ULimenMeshInstanceBuilder`, but overrides the point calculation and spawning behavior: it chooses one candidate static mesh, samples positions from the box, and assigns each instance a randomized rotation and uniform scale.

Use it instead of the base builder when a filled randomized scatter is wanted rather than a grid-shaped boundary shell. Mesh selection, positions, rotations, and scales all draw from `ULimenGlobalRandomStreamSubsystem`; this component does not maintain a separate random stream.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `NumberOfInstances` | `uint16` | `1` | `EditAnywhere`, `Category="Limen|Params"`, `meta=(ClampMin="0")` | Number of positions sampled and instance transforms submitted during a spawn. |
| `MaxRotation` | `FRotator` | Not explicitly assigned by the constructor | `EditAnywhere`, `Category="Limen|Params"` | Per-axis upper rotation bound passed to `FRandRange` for each instance. |
| `MinRotation` | `FRotator` | Not explicitly assigned by the constructor | `EditAnywhere`, `Category="Limen|Params"` | Per-axis lower rotation bound passed to `FRandRange` for each instance. |
| `MaxScale` | `float` | `1.f` | `EditAnywhere`, `Category="Limen|Params"`, `meta=(ClampMin="0")` | Upper bound of the per-instance uniform scale multiplier. |
| `MinScale` | `float` | `1.f` | `EditAnywhere`, `Category="Limen|Params"`, `meta=(ClampMin="0")` | Lower bound of the per-instance uniform scale multiplier. |
| `StaticMeshes` | `TArray<TSoftObjectPtr<UStaticMesh>>` | Empty | `EditAnywhere`, `Category="Limen|Params"` | Candidate meshes. The spawn entry point selects one random array element and synchronously loads it before building instances. |

The inherited protected `GenerationParams` property configures the box corners. Its fields are documented in [FGenerationParameters](procedural-mesh-api-f-generation-parameters.md).

## Functions

### `ULimenRandomMeshInstance`

```cpp
ULimenRandomMeshInstance();
```

* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Disables component ticking and initializes `NumberOfInstances` to `1`, `MaxScale` to `1.f`, and `MinScale` to `1.f`. It does not assign explicit values to the rotation bounds.

### `StartSpawningInstances`

```cpp
virtual void StartSpawningInstances() override;
```

* **Specifiers:** C++ override of the base method, which is `BlueprintCallable` and `CallInEditor`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Returns immediately if `StaticMeshes` is empty, leaving the currently assigned mesh and instances unchanged. Otherwise, checks that the global random-stream subsystem exists, selects a candidate index using the global stream's `RandRange(0, StaticMeshes.Num() - 1)`, and synchronously loads that soft object. If loading fails, it logs a warning with the component path and selected index, then returns before assigning the mesh, updating the bounds, or clearing current instances. On success, it assigns the mesh, rebuilds the generation box from the inherited corner settings, clears current instances, and calls the overridden `SpawnInstances()`.

### `CalculatePoints`

```cpp
virtual TArray<FVector> CalculatePoints() const override;
```

* **Specifiers:** Private virtual override; C++ only
* **Parameters:** None.
* **Returns:** An array sized to `NumberOfInstances`, with one sampled position per entry.
* **Behavior:** Checks for the global random-stream subsystem, resizes the result to the configured count, and fills each slot with `RandPointInBox(InstanceAreaBoundingBox)`. Unlike the base implementation, it does not validate the static mesh, bounds, or box dimensions before requesting points.

### `SpawnInstances`

```cpp
virtual void SpawnInstances() override;
```

* **Specifiers:** Private virtual override; C++ only
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Gets the component transform and calculated positions. For each point, draws pitch, yaw, and roll independently from their configured minimum/maximum bounds and draws one scale multiplier between `MinScale` and `MaxScale`; the multiplier is applied uniformly on all axes. It composes each point/rotation/scale transform with the component transform, then calls `AddInstances(Transforms, false, true)` to add the transforms in world space without requesting returned instance indices. The public spawn entry point clears prior instances before reaching this method.

## Lifecycle & Usage Notes

Configure the inherited volume, candidate mesh list, count, and random ranges before calling `StartSpawningInstances()`. Spawning is explicit and synchronous; neither the constructor nor `BeginPlay()` generates instances. The selected soft mesh is synchronously loaded, which can incur a load during the call. A failed load logs a warning and leaves the previously assigned mesh and scatter untouched; an empty candidate list is also a no-op and does not clear a prior scatter.

All random draws use the global random stream in sequence: mesh selection occurs first, followed by one box-point draw per requested instance, then the three rotation draws and scale draw for each transform. Calls therefore advance shared stream state.

## Related

* [Random Mesh Scattering](procedural-mesh-system-random-mesh-scattering.md)
* [Quick Start: Random Mesh Scattering](procedural-mesh-quickstart-random-mesh-scattering.md)
* [ULimenMeshInstanceBuilder API](procedural-mesh-api-ulimen-mesh-instance-builder.md)
* [FGenerationParameters API](procedural-mesh-api-f-generation-parameters.md)