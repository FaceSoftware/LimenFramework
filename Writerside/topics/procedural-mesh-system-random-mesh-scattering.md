# Random Mesh Scattering

| |
:--- | :--- |
**Module** | `ProceduralMesh` |
**Entry Point** | `ULimenRandomMeshInstance::StartSpawningInstances()` |
**Dependencies** | `Core`, `CoreUObject`, `Engine`, `LimenGlobalRandomStream` |

## Overview & Problem Solved

This system adds visual variation to a box-shaped area, for example debris, rocks, or foliage-like props. Each build picks **one** mesh from a list, then places a fixed number of copies at random positions with random rotation and uniform scale.

All copies in one component use the same mesh. To mix several meshes in one area, use several components.

Use [Boundary Shell Generation](procedural-mesh-system-boundary-shell-generation.md) instead when you need a regular layout around the edges of the volume.

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`ULimenRandomMeshInstance`](procedural-mesh-api-ulimen-random-mesh-instance.md) | Instanced static mesh component. Chooses the mesh, generates random transforms, and replaces its instances. |
[`ULimenMeshInstanceBuilder`](procedural-mesh-api-ulimen-mesh-instance-builder.md) | Base class. Supplies `GenerationParams`, `InstanceAreaBoundingBox`, and the entry point signature. |
[`FGenerationParameters`](procedural-mesh-api-f-generation-parameters.md) | Volume corners. |
`ULimenGlobalRandomStreamSubsystem` | Source of every random value. See [Random Stream](limen-global-random-stream-system-random-stream.md). |

### Configuration

All of these are `protected` and `EditAnywhere` only. They have no public setters and no Blueprint access.

Property | Type | Default | Meaning |
:------- | :--- | :------ | :------ |
`StaticMeshes` | `TArray<TSoftObjectPtr<UStaticMesh>>` | Empty | Candidate meshes. One is chosen per build. |
`NumberOfInstances` | `uint16` | `1` | Copies to place. The type limits this to 65535. |
`MinRotation` / `MaxRotation` | `FRotator` | Zero | Range for pitch, yaw, and roll, each drawn separately. |
`MinScale` / `MaxScale` | `float` | `1.0` | Range for one uniform scale factor per instance. |
`GenerationParams.Origin` | `FVector` | `(0,0,0)` | First corner of the volume, in component space. |
`GenerationParams.Length` | `FVector` | `(0,0,0)` | Opposite corner of the volume. It is not a size. |

The other `FGenerationParameters` members (`MeshOffset`, `bRandomOffset`, `RandomOffsetMin`, `RandomOffsetMax`) are inherited and visible in the editor, but scattering ignores them.

## Lifecycle & Data Flow

1. **Initialization:** The constructor disables ticking and sets the instance count to 1 and both scale bounds to 1. The inherited `BeginPlay()` generates nothing.
2. **Runtime Execution:** `StartSpawningInstances()` replaces the base implementation without calling it.
    1. It returns immediately if `StaticMeshes` is empty. Existing instances are kept.
    2. It gets the random stream subsystem and asserts with `check` that it exists.
    3. It draws an index and loads that mesh with `LoadSynchronous()`. If the result is null, it logs a warning and returns, keeping the current mesh and instances. Otherwise it calls `SetStaticMesh()`, which overwrites any mesh assigned earlier.
    4. It builds `InstanceAreaBoundingBox` from `Origin` and `Length`.
    5. It calls `ClearInstances()`, then `SpawnInstances()`.
    6. `SpawnInstances()` calls `CalculatePoints()`, which draws one `RandPointInBox()` position per instance.
    7. For each point it draws a rotation and a scale, combines them with the component transform, and submits the whole batch with `AddInstances()` in world space.
3. **Teardown:** The system registers no delegates, timers, or async loads. Instances are released with the component.

### Failed Mesh Load

An unset or unloadable entry aborts the build. The component logs this warning under `LogLimenRandomMeshInstance`:

```text
<component path>: StaticMeshes[<index>] is unset or failed to load; keeping the current mesh and instances.
```

The component does not retry with another entry, and `StartSpawningInstances()` returns nothing to the caller.

### Random Draws

One build with `N` instances draws `1 + 7N` values from the global stream:

* 1 for the mesh index.
* 3 per instance for the position.
* 3 per instance for the rotation.
* 1 per instance for the scale.

Draws are made even when a minimum equals its maximum. A build that stops on a failed mesh load has already used the 1 draw for the mesh index. Any other consumer of the stream that draws between builds changes later results.

The three rotation draws are written as arguments to one constructor call. C++ does not define the order in which arguments are evaluated, so the same seed may give different rotations with a different compiler or platform.

The component uses `GetGlobalRandomStream()` and draws from the returned stream directly, not through the subsystem's wrapper methods.

<!-- TODO: verify whether direct stream access bypasses any synchronization in ULimenGlobalRandomStreamSubsystem (outside this module). -->

## Decoupling & Extension Points

The module defines no interfaces, delegates, or `BlueprintNativeEvent` hooks. Extension is by C++ subclassing.

Member | Access | Use |
:----- | :----- | :-- |
`StartSpawningInstances()` | public virtual | Wrap the build, for example to run logic after instances exist. |
Configuration properties | protected | Set values from a subclass. |
`CalculatePoints() const` | private virtual | Override to use a different distribution, such as a disc. |
`SpawnInstances()` | private virtual | Override to change rotation, scale, or submission. It must not rely on `Super::`. |

`SpawnInstances()` itself does not clear the component. The clearing happens in `StartSpawningInstances()`.

## Limitations & Edge Cases

* **Bad list entries.** A list with some unset entries fails only when one of them is drawn, so the problem can appear intermittently.
* **Zero instances.** With `NumberOfInstances` set to `0`, a build still selects a mesh and clears the old instances.
* **Hitches.** `LoadSynchronous()` blocks the calling thread while an unloaded mesh is read.
* **No volume validation.** Unlike the shell builder, scattering does not check for an empty, reversed, or NaN box. A zero-size box stacks every instance on one point. Reversed corners still produce points between them.
* **No collision or spacing test.** Instances can overlap each other and the surroundings.
* **Pivot placement.** Only the pivot is guaranteed to be inside the box. The mesh itself can extend outside it.
* **Range order.** Each minimum and maximum pair is passed straight to `FRandRange`. The `ClampMin="0"` setting on the scales limits editor input only.
* **Static mobility.** Unreal, not this module, refuses `SetStaticMesh()` on a registered component with `Static` mobility after play has begun. Keep the component `Movable` or `Stationary` for runtime builds.
* **Networking.** Nothing is replicated, and this module does not synchronize the random stream between machines.
* **Threading.** Call the component from the game thread.

## Related
* [Quick Start: Random Mesh Scattering](procedural-mesh-quickstart-random-mesh-scattering.md)
* [Module Overview](procedural-mesh-overview.md)
