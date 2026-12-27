# EObjectiveState

| | |
| :--- | :--- |
| **Module** | `LimenObjectives` |
| **Header** | `#include "Managers/LimenObjective.h"` |
| **Inherits** | `uint8` (scoped enum) |
| **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

`EObjectiveState` is the lifecycle state stored in `FObjectiveData` for an `ALimenObjective`. Gameplay code and Blueprint graphs can inspect it to distinguish an objective that has not been started, is active, has completed, or is marked impossible. The enum names describe the intended state meanings; transitions are performed by the objective actor, not by the enum.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `NotStarted` | `EObjectiveState` | First enumerator | None | Objective has not yet started. `FObjectiveData::State` defaults to this value. |
| `InProgress` | `EObjectiveState` | — | None | Objective is currently active. `ALimenObjective::BindToPlayer` changes a not-started objective to this value. |
| `Completed` | `EObjectiveState` | — | None | Objective has been completed. `ALimenObjective::IsCompleted` tests exactly for this value. |
| `Impossible` | `EObjectiveState` | — | None | Intended to represent an objective that cannot be completed. This enum value alone does not prevent `ALimenObjective::CompleteObjective` from changing the state to `Completed`. |

## Lifecycle & Usage Notes

The enum has no methods or independent lifecycle. `FObjectiveData` persists its state with the `SaveGame` specifier. `ALimenObjective::BindToPlayer` only starts objectives in `NotStarted`; `CompleteObjective` returns early only for an already-`Completed` objective and otherwise sets the state to `Completed`, including when the current state is `Impossible`.

## Related
* [Objective Lifecycle](limen-objectives-system-objective-lifecycle.md)
* [Quick Start: Objective Lifecycle](limen-objectives-quickstart-objective-lifecycle.md)
* [Module Overview](limen-objectives-overview.md)
* [`FObjectiveData` API Reference](limen-objectives-api-f-objective-data.md)
* [`ALimenObjective` API Reference](limen-objectives-api-alimen-objective.md)