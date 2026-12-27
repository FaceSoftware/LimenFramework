# Boundary Shell Generation

| |
:--- | :--- |
**Module** | `ProceduralMesh` |
**Entry Point** | `ULimenMeshInstanceBuilder::StartSpawningInstances()` |
**Dependencies** | `Core`, `CoreUObject`, `Engine`, `LimenGlobalRandomStream` |

## Overview & Problem Solved

This system lines the outside of a box with copies of one static mesh. It treats the box as a 3D grid whose cell size comes from the mesh bounds, and places instances only in the outermost cells. Typical uses are enclosures, room blockouts, and perimeter walls.

Interior cells are skipped, which keeps the instance count proportional to the surface of the box rather than its volume. All copies are rendered by one instanced static mesh component instead of one actor or component per piece.

Use [Random Mesh Scattering](procedural-mesh-system-random-mesh-scattering.md) instead when you want irregular placement, random rotation or scale, or a random choice of mesh.

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`ULimenMeshInstanceBuilder`](procedural-mesh-api-ulimen-mesh-instance-builder.md) | Instanced static mesh component. Validates the input, computes grid positions, and replaces its own instances. |
[`FGenerationParameters`](procedural-mesh-api-f-generation-parameters.md) | Volume corners and grid offsets, stored in the protected `GenerationParams` property. |
`ULimenGlobalRandomStreamSubsystem` | Supplies random offsets. Used only when `bRandomOffset` is `true`. See [Random Stream](limen-global-random-stream-system-random-stream.md). |

The component owns its instances and keeps no state outside itself. Its only link to another system is the random stream.

### Generation Parameters

Member | Type | Default | Meaning |
:----- | :--- | :------ | :------ |
`Origin` | `FVector` | `(0,0,0)` | Minimum corner of the volume, in component space. |
`Length` | `FVector` | `(0,0,0)` | **Maximum corner** of the volume, in component space. It is not a size, despite the name. |
`MeshOffset` | `FVector` | `(0,0,0)` | Fixed gap between cells. It also shifts the whole grid by the same amount. |
`bRandomOffset` | `bool` | `false` | Uses random offsets instead of `MeshOffset`. |
`RandomOffsetMax` | `FVector` | `(0,0,0)` | Upper offset bound. It also sets the gap used to compute the grid step. |
`RandomOffsetMin` | `FVector` | `(0,0,0)` | Lower offset bound. |

`GenerationParams` is `EditAnywhere` only. It has no public setter and no Blueprint access. Set it in the Details panel, or from a C++ subclass.

The offsets carry `ClampMin="0"`, which limits editor input. C++ code can still assign negative values.

## Lifecycle & Data Flow

1. **Initialization:** The constructor disables ticking. `BeginPlay()` only calls `Super::BeginPlay()`, so nothing is generated automatically.
2. **Runtime Execution:**
    1. `StartSpawningInstances()` returns immediately if no static mesh is assigned. Existing instances are left as they are.
    2. It builds `InstanceAreaBoundingBox` from `Origin` and `Length`, then calls `SpawnInstances()`.
    3. `SpawnInstances()` calls `CalculatePoints()`.
    4. Each point is combined with the component transform into a world transform.
    5. `ClearInstances()` removes all current instances, then `AddInstances()` adds the new set in one batch. The returned indices are stored in the private `InstanceIndices` array.
3. **Teardown:** The system registers no delegates, timers, or threads. Instances are released with the component.

### Grid Calculation

`CalculatePoints()` returns an empty array if any of these is true:

* No static mesh is assigned.
* The generation box or the mesh bounding box is not valid.
* A box corner contains NaN.
* The volume size is zero or negative on any axis.
* The grid step is zero or negative on any axis.

Otherwise it works per axis:

```text
step  = mesh bounding box size + maximum offset
count = ceil(volume size / step)
point = Origin + (x, y, z) * step + offset
```

"Maximum offset" is `RandomOffsetMax` when `bRandomOffset` is `true`, and `MeshOffset` otherwise.

A cell is emitted when `x`, `y`, or `z` is the first or last index on its axis. For counts `Nx`, `Ny`, and `Nz`, the number of instances is:

```text
Nx*Ny*Nz - max(Nx-2, 0) * max(Ny-2, 0) * max(Nz-2, 0)
```

If any axis has one or two cells, there is no interior, so every cell is filled.

Because an empty result still passes through `ClearInstances()`, shrinking the volume to nothing removes the previous shell.

### Random Offsets

With `bRandomOffset` enabled, offsets are drawn inside the grid loops and are not independent for every instance:

Axis | Drawn once per | Effect |
:--- | :------------- | :----- |
X | `x` index | All instances in one X slice share the X offset. |
Y | `(x, y)` column | All instances in one vertical column share the Y offset. |
Z | cell | Every cell has its own Z offset. |

The draws also happen for interior cells that are never emitted. One build consumes `Nx + Nx*Ny + Nx*Ny*Nz` values from the global random stream. With `bRandomOffset` disabled, it consumes none.

<!-- TODO: verify intent. The header describes a random per-instance offset, but X and Y offsets are shared per slice and per column. -->

Each draw calls `RandomFloatRange()` with `RandomOffsetMax` as the first argument and `RandomOffsetMin` as the second. The pointer returned by `ULimenGlobalRandomStreamSubsystem::Get()` is not checked first.

<!-- TODO: verify that RandomFloatRange (LimenGlobalRandomStream module) accepts its bounds in (max, min) order. -->

## Decoupling & Extension Points

The module defines no interfaces, delegates, or `BlueprintNativeEvent` hooks. Extension is by C++ subclassing.

Member | Access | Use |
:----- | :----- | :-- |
`StartSpawningInstances()` | public virtual | Replace or wrap the whole build sequence. |
`GenerationParams` | protected | Configure the volume from a subclass. |
`InstanceAreaBoundingBox` | protected | Read or set the active volume. |
`CalculatePoints() const` | private virtual | Override to supply a different layout. |
`SpawnInstances()` | private virtual | Override to change transforms or how instances are submitted. |

A subclass may override the private virtual functions, but cannot call the `Super::` versions of them.

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Components/LimenMeshInstanceBuilder.h"
#include "RowMeshComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class YOURGAME_API URowMeshComponent : public ULimenMeshInstanceBuilder
{
	GENERATED_BODY()

private:
	// Five positions along X, starting at the minimum corner of the volume.
	virtual TArray<FVector> CalculatePoints() const override
	{
		TArray<FVector> Points;
		for (int32 Index = 0; Index < 5; ++Index)
		{
			Points.Add(InstanceAreaBoundingBox.Min + FVector(Index * 200.f, 0.f, 0.f));
		}
		return Points;
	}
};
```

The base `StartSpawningInstances()` still requires a static mesh and still applies the component transform.

## Limitations & Edge Cases

* **Pivot placement.** Each point is where the mesh pivot goes. The builder does not correct for the pivot, so a center-pivot mesh sticks out half a mesh beyond the minimum corner.
* **Overshoot.** The cell count rounds up, so the last cells can extend past the maximum corner. A size that is very slightly above an exact multiple of the step adds a whole extra layer.
* **Flat meshes.** A mesh with zero size on an axis needs a positive offset on that axis, or nothing is generated.
* **Cost.** The loops visit every grid cell, including skipped ones. There is no upper limit on the grid size, and the whole build runs synchronously on the calling thread.
* **Rotation and scale.** Instances always have no local rotation and unit local scale. They follow the component's transform.
* **No automatic rebuild.** Changing the parameters, the mesh, or the mesh bounds does nothing until `StartSpawningInstances()` is called again.
* **Manual instances.** A rebuild removes every instance on the component, including ones you added yourself.
* **Networking.** The module replicates nothing. Each machine must generate its own instances. With random offsets, matching results need the same seed and the same order of draws.
* **Threading.** Call the component from the game thread.

## Related
* [Quick Start: Boundary Shell Generation](procedural-mesh-quickstart-boundary-shell-generation.md)
* [Module Overview](procedural-mesh-overview.md)
