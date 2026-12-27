# FObjectiveData

| | |
| :--- | :--- |
| **Module** | `LimenObjectives` |
| **Header** | `#include "Managers/LimenObjective.h"` |
| **Inherits** | None |
| **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FObjectiveData` is the reflected value object holding an objective's stable name, player-facing text, lifecycle state, and progress values. `ALimenObjective` keeps one as its runtime/save-game state and passes it through objective delegates. The struct does not implement progress rules or validate values; those decisions belong to gameplay code and the objective actor.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `UniqueName` | `FName` | Engine default (`NAME_None`) | `EditDefaultsOnly, SaveGame` | Stable identity value copied with the rest of the objective data. The objective actor's save matching method returns its configured `UniqueName` member. |
| `Title` | `FText` | Empty text | `EditDefaultsOnly, BlueprintReadWrite, SaveGame` | Display title. The actor initializes it from its configured title when `Start()` runs or when `ResetObjective()` is called. |
| `Description` | `FText` | Empty text | `EditDefaultsOnly, BlueprintReadWrite, SaveGame` | Display description, initialized by the actor alongside the title. |
| `State` | `EObjectiveState` | `EObjectiveState::NotStarted` | `BlueprintReadWrite, SaveGame` | Current lifecycle state. |
| `CurrentProgress` | `float` | `0.f` | `BlueprintReadWrite, SaveGame` | Current progress value. This struct does not update or constrain it. |
| `MaxProgress` | `float` | `0.f` | `BlueprintReadWrite, SaveGame` | Progress threshold supplied by the owning objective/gameplay implementation. This struct does not enforce completion against it. |

## Functions

### `operator=`
```cpp
void operator=(const FObjectiveData& Other);
```
* **Specifiers:** C++ only
* **Parameters:**
  * `Other` — Source data whose fields are copied.
* **Returns:** Nothing; this overload has a `void` return type.
* **Behavior:** Copies `UniqueName`, `Title`, `Description`, `State`, `CurrentProgress`, and `MaxProgress` individually.

## Lifecycle & Usage Notes

The type is a value struct and has no independent ownership or lifecycle. Its `SaveGame` fields are used as objective state data. The struct itself does not mutate progress or emit events; `ALimenObjective::SetObjectiveProgress` updates the progress values and broadcasts `OnObjectiveUpdated` when they change.

## Related
* [Objective Lifecycle](limen-objectives-system-objective-lifecycle.md)
* [Quick Start: Objective Lifecycle](limen-objectives-quickstart-objective-lifecycle.md)
* [Module Overview](limen-objectives-overview.md)
* [`EObjectiveState` API Reference](limen-objectives-api-e-objective-state.md)
* [`ALimenObjective` API Reference](limen-objectives-api-alimen-objective.md)