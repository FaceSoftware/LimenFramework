# ProceduralMesh Module

|                   |                               |
:------------------ | :---------------------------- |
**Plugin**          | `LimenProceduralGeneration`   |
**Module**          | `ProceduralMesh`              |
**Type**            | `Runtime`                     |
**Loading Phase**   | `Default`                     |
**Export Macro**    | `PROCEDURALMESH_API`          |

## Overview

`ProceduralMesh` fills a box-shaped volume with copies of a static mesh. Both of its components derive from `UInstancedStaticMeshComponent`, so the component you add to an actor is also the component that owns and renders the generated instances.

The module does not build or edit mesh geometry. It only decides where instances of existing `UStaticMesh` assets go. Despite its name, it does not use Unreal's `ProceduralMeshComponent`.

Generation is always explicit. Neither component spawns anything in `BeginPlay`. Call `StartSpawningInstances()` from C++ or Blueprint, or use the editor button that `CallInEditor` adds to the Details panel.

## Systems

System                    | What it does | Documentation |
:------------------------ | :----------- | :------------ |
Boundary Shell Generation | Places one mesh on the outer cells of a 3D grid, leaving the inside empty | [Architecture](procedural-mesh-system-boundary-shell-generation.md) · [Quick Start](procedural-mesh-quickstart-boundary-shell-generation.md) |
Random Mesh Scattering    | Picks one mesh from a list and scatters copies with random position, rotation, and uniform scale | [Architecture](procedural-mesh-system-random-mesh-scattering.md) · [Quick Start](procedural-mesh-quickstart-random-mesh-scattering.md) |

Random Mesh Scattering is implemented as a subclass of the shell builder. It shares the generation volume and the `StartSpawningInstances()` entry point, but replaces the placement logic.

## Public Types

Each public type has a dedicated API reference page with its properties, callable methods, and implementation behavior.

Type | Header | Role |
:--- | :--- | :--- |
[`ULimenMeshInstanceBuilder`](procedural-mesh-api-ulimen-mesh-instance-builder.md) | `Components/LimenMeshInstanceBuilder.h` | Base instanced mesh component. Builds the boundary shell. |
[`ULimenRandomMeshInstance`](procedural-mesh-api-ulimen-random-mesh-instance.md) | `Components/LimenRandomMeshInstance.h` | Subclass that scatters a randomly chosen mesh. |
[`FGenerationParameters`](procedural-mesh-api-f-generation-parameters.md) | `Components/LimenMeshInstanceBuilder.h` | `USTRUCT` holding the volume corners and grid offsets. |
[`FProceduralMeshModule`](procedural-mesh-api-f-procedural-mesh-module.md) | `ProceduralMesh.h` | `IModuleInterface` entry point registered with `IMPLEMENT_MODULE`. |

## Module Lifecycle

`FProceduralMeshModule::StartupModule()` and `ShutdownModule()` are both empty. There is nothing to initialize before using the components. The module declares no subsystems, delegates, Gameplay Tags, or Developer Settings.

Its only log category is `LogLimenRandomMeshInstance`, private to the random scattering implementation. It reports a warning when the chosen mesh is unset or fails to load.

## Module Dependencies

From `ProceduralMesh.Build.cs`:

Visibility | Modules |
:--------- | :------ |
Public     | `Core`, `CoreUObject`, `Engine`, `LimenCore`, `LimenGlobalRandomStream` |
Private    | `Slate`, `SlateCore`, `LimenCore`, `LimenProceduralGeneration` |

* `LimenGlobalRandomStream` supplies all randomness through [`ULimenGlobalRandomStreamSubsystem`](limen-global-random-stream-system-random-stream.md).
* `LimenCore` is listed as both a public and a private dependency.
* No runtime source file in this module includes a header from `LimenCore` or `LimenProceduralGeneration`.

<!-- TODO: verify whether the private LimenProceduralGeneration and LimenCore dependencies are still needed. -->

## Plugin Dependencies

`LimenProceduralGeneration.uplugin` enables one plugin dependency, `LimenCore`. The plugin is marked both beta and experimental.

## Automated Tests

The tests under `Private/Tests/` are compiled when `WITH_DEV_AUTOMATION_TESTS` is set. All of them exercise `ULimenMeshInstanceBuilder`. The workload tests also include a metrics header shared by the plugin, `Source/Tests/LimenProceduralMetrics.h`, which is outside this module.

Test name | Covers |
:-------- | :----- |
`Limen.ProceduralGeneration.Mesh.BoundaryGrid` | A 3×3×3 grid produces the 26 shell positions, including the fixed offset. |
`Limen.ProceduralGeneration.Mesh.Regeneration` | Rebuilding replaces instances, including on a moved, rotated, and scaled component. An empty volume clears them. |
`Limen.ProceduralGeneration.Mesh.InvalidGeometry` | Missing mesh, zero or negative grid step, and invalid box produce no points. |
`LimenPerformance.ProceduralGeneration.Mesh.FixedSeedScaling` | Timing and memory observations for grid sides of 4, 16, and 32 (performance filter). |
`LimenStress.ProceduralGeneration.Mesh.RepeatedBuildDestroy` | 64 build, rebuild, and destroy cycles with garbage collection checks (stress filter). |

`ULimenRandomMeshInstance` has no automated tests in this module.

<!-- TODO: verify the minimum engine version. The uplugin declares 5.3, but the tests use EAutomationTestFlags_ApplicationContextMask, which appears to require 5.5 or later. -->
