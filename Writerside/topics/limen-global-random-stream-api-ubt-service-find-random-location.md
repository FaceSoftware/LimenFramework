# UBTService_FindRandomLocation

 | |
 :--- | :--- |
 **Module** | `LimenGlobalRandomStream` |
 **Header** | `#include "BTServices/BTService_FindRandomLocation.h"` |
 **Inherits** | `UBTService` |
 **Reflection** | `UCLASS(meta=(DeprecatedNode, DeprecationMessage="Use an EQS query instead."))` |

## Purpose & Role

`UBTService_FindRandomLocation` periodically asks the world navigation data for a reachable point near an actor selected from the Blackboard. It rejects candidates closer than the configured minimum distance and writes the first acceptable location to an output Blackboard vector key. Use it when a Behavior Tree needs a roaming destination relative to an actor.

Unlike [`UBTDecorator_RandomChance`](limen-global-random-stream-api-ubt-decorator-random-chance.md), this service does not draw from the shared `FRandomStream`: `ANavigationData::GetRandomReachablePointInRadius` chooses its candidates. Setting the subsystem seed therefore does not make these destinations reproducible.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `MaxAttempts` | `int32` | `16` | `EditAnywhere` | Maximum candidate samples attempted in a tick before the service gives up. |
 `OutLocation` | `FBlackboardKeySelector` | Default-constructed | `EditAnywhere` | Selected Blackboard key that receives the found location through `SetValueAsVector`. It must refer to a vector value. |
 `SearchOrigin` | `FBlackboardKeySelector` | Default-constructed; configured with an `AActor` object filter | `EditAnywhere` | Blackboard key resolved as an actor; that actor's location is the search origin. |
 `MaxRadius` | `float` | `10000` | `EditAnywhere` | Radius passed to navigation point sampling. |
 `MinRadius` | `float` | `5000` | `EditAnywhere` | Minimum distance threshold: a candidate is accepted only when its squared distance from the origin is at least `MinRadius` squared. |

## Functions

### `UBTService_FindRandomLocation`

```cpp
UBTService_FindRandomLocation();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets `MaxAttempts` to 16, `MaxRadius` to 10000, and `MinRadius` to 5000. In editor builds it exposes ticking on search start. It adds an object filter restricting `SearchOrigin` to `AActor` values.

### `OnSearchStart`

```cpp
virtual void OnSearchStart(FBehaviorTreeSearchData& SearchData) override;
```
* **Specifiers:** C++ override of `UBTService::OnSearchStart`.
* **Parameters:** `SearchData` — Behavior Tree search state, passed to the base implementation.
* **Returns:** Nothing.
* **Behavior:** Calls only `Super::OnSearchStart(SearchData)`; it does not initialize keys or perform a location search.

### `TickNode`

```cpp
virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
```
* **Specifiers:** C++ override of `UBTService::TickNode`.
* **Parameters:** `OwnerComp` — Behavior Tree and Blackboard owner; `NodeMemory` — service node memory forwarded to the base method; `DeltaSeconds` — elapsed time, forwarded to the base method but otherwise unused.
* **Returns:** Nothing.
* **Behavior:** Calls the base tick, then returns if the current `UNavigationSystemV1` or existing default navigation data is unavailable. It resolves `SearchOrigin` against the Blackboard asset and returns if the selector is none. It casts the selected Blackboard object to `AActor`, uses its location as origin, and tries up to `MaxAttempts` calls to `GetRandomReachablePointInRadius` using `MaxRadius`. The first location whose squared distance from the origin is at least `MinRadius` squared is written to `OutLocation.SelectedKeyName` as a vector. If no candidate qualifies, it returns without updating the output key.

## Lifecycle & Usage Notes

This node is marked deprecated in its class metadata; use an EQS query instead for new Behavior Trees. If maintaining an existing tree, select an actor-valued Blackboard key for `SearchOrigin` and a vector-valued key for `OutLocation`. A missing navigation system, missing existing nav data, a none origin selector, or failure to meet the minimum distance leaves the output key unchanged. If `MaxRadius` is smaller than the magnitude of `MinRadius`, no candidate can satisfy the distance test; non-positive `MaxAttempts` also skips all samples. The code assumes the resolved origin object is a valid actor and does not check it for null before calling `GetActorLocation()`. <!-- BUG: A null or non-actor SearchOrigin value makes Cast<AActor> return null, then TickNode dereferences it. -->

## Related
* [Behavior Tree Nodes System](limen-global-random-stream-system-behavior-tree-nodes.md)
* [Behavior Tree Nodes Quick Start](limen-global-random-stream-quickstart-behavior-tree-nodes.md)
* [Random Chance Decorator API](limen-global-random-stream-api-ubt-decorator-random-chance.md)