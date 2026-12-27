# ULimenObjectiveDataAsset

| | |
| :--- | :--- |
| **Module** | `LimenObjectives` |
| **Header** | `#include "DataAssets/LimenObjectiveDataAsset.h"` |
| **Inherits** | `UDataAsset` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenObjectiveDataAsset` is an editor-authored asset containing an objective's stable name and player-facing title and description. It provides a reusable content-data shape, but the class implementation in this module only declares these fields: `ALimenObjective` does not read this asset or automatically copy its values. Code that wants to use it must explicitly connect the asset's fields to objective data.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `UniqueName` | `FName` | Engine default (`NAME_None`) | `EditDefaultsOnly` | Stable identifier authored on the asset. The class has no setter or runtime behavior that consumes it. |
| `Title` | `FText` | Empty text | `EditDefaultsOnly, BlueprintReadWrite` | Player-facing title stored by the asset. |
| `Description` | `FText` | Empty text | `EditDefaultsOnly, BlueprintReadWrite` | Player-facing description stored by the asset. |

## Functions

The class declares no public or protected methods of its own. Its matching `.cpp` contains only the header include and defines no additional behavior.

## Lifecycle & Usage Notes

Create and populate the data asset in the editor. Its fields are not wired into objective spawning, loading, or display by this module; consumers must explicitly read them. No explicit constructor overrides the engine's default field values.

## Related
* [Objective Lifecycle](limen-objectives-system-objective-lifecycle.md)
* [Quick Start: Objective Lifecycle](limen-objectives-quickstart-objective-lifecycle.md)
* [Module Overview](limen-objectives-overview.md)
* [`ALimenObjective` API Reference](limen-objectives-api-alimen-objective.md)
* [`FObjectiveData` API Reference](limen-objectives-api-f-objective-data.md)