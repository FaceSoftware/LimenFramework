# UBTService_GetActorLocation

| | |
| :--- | :--- |
| **Module** | `LimenAI` |
| **Header** | `#include "BTService/BTService_GetActorLocation.h"` |
| **Inherits** | `UBTService` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

This Behavior Tree service copies an actor's world location into a vector blackboard key while the service ticks. It provides a blackboard location that other nodes can consume without needing to calculate actor position themselves. The service stores two configurable key selectors; it does not cache the actor or location between ticks.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OutLocation` | `FBlackboardKeySelector` | Engine-default selector; set in the Behavior Tree | `EditAnywhere` | Output key. The constructor adds a vector-key filter. |
| `Target` | `FBlackboardKeySelector` | Engine-default selector; set in the Behavior Tree | `EditAnywhere` | Input key. The constructor adds an object-key filter restricted to `AActor`. |

## Functions

### `UBTService_GetActorLocation`

```cpp
UBTService_GetActorLocation();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Adds an object filter for `Target` with `AActor` as its base class and a vector filter for `OutLocation`.

### `OnSearchStart`

```cpp
virtual void OnSearchStart(FBehaviorTreeSearchData& SearchData) override;
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `SearchData` — Behavior Tree search context passed to the base service.
* **Returns:** Nothing.
* **Behavior:** Calls `UBTService::OnSearchStart` and performs no additional key resolution or blackboard update.

### `TickNode`

```cpp
virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `OwnerComp` — Behavior Tree component supplying the blackboard and world.
  * `NodeMemory` — Node memory forwarded to the base service.
  * `DeltaSeconds` — Tick delta forwarded to the base service.
* **Returns:** Nothing.
* **Behavior:** Calls the base tick, then returns if the blackboard or its asset is invalid. It resolves local copies of both selectors against the asset and returns if the output key is not set. It reads the target object only when the resolved target key is set. If the target is invalid or belongs to another world, it clears the output key; otherwise, it writes `TargetActor->GetActorLocation()` to the vector key.

## Lifecycle & Usage Notes

Configure both selectors in the Behavior Tree and ensure the blackboard has an actor-compatible object key and a vector key. The values are refreshed on service ticks, at the interval configured through inherited `UBTService` settings. The input key need not resolve for the service to run; in that case the output is cleared. `OnSearchStart` only calls its parent, so the location is not refreshed there.

## Related

* [Movement & Targeting](limen-ai-system-movement-and-targeting.md)
* [Quick Start: Movement & Targeting](limen-ai-quickstart-movement-and-targeting.md)