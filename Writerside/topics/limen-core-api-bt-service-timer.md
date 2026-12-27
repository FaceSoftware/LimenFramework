# UBTService_Timer

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BTServices/BTService_Timer.h"` |
| **Inherits** | `UBTService` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

This behavior-tree service measures elapsed world time while its node is relevant and writes `true` to a selected boolean blackboard key when the deadline passes. Duration can be a literal or a blackboard-backed `FValueOrBBKey_Float`; optional looping reschedules the deadline. Use it when behavior-tree tasks need a timer condition, rather than a replicated actor-component timer.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Duration` | `FValueOrBBKey_Float` | `5.f` | `EditAnywhere, Category="Timer"` | Duration in seconds, resolved against the active behavior-tree component when starting/restarting. |
| `bLoop` | `bool` | `false` | `EditAnywhere, Category="Timer"` | When true, starts another duration after the deadline. |
| `DoneKey` | `FBlackboardKeySelector` | Default initialized | `EditAnywhere, Category="Blackboard"` | Boolean key set when elapsed and reset when relevance begins/ends. |

## Functions

### `UBTService_Timer`
```cpp
UBTService_Timer();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Names the node `Timer Service`, sets a 0.1-second tick interval, requests become/tick/cease-relevant notifications, sets a five-second duration, and disables looping.

### `GetInstanceMemorySize`
```cpp
virtual uint16 GetInstanceMemorySize() const override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** `sizeof(FTimerMem)`, allocating a per-node deadline and fired flag.
* **Behavior:** Lets each behavior-tree instance keep its own timer state.

### `InitializeFromAsset`
```cpp
virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `Asset` — Behavior tree asset.
* **Returns:** None.
* **Behavior:** Calls the base implementation and resolves `DoneKey` against the blackboard asset if one is available.

### `OnBecomeRelevant`
```cpp
virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `OwnerComp` — Owning behavior-tree instance; `NodeMemory` — its allocated `FTimerMem` storage.
* **Returns:** None.
* **Behavior:** Sets deadline to world time plus resolved duration, clears the fired flag, and clears the selected blackboard key when a valid blackboard/key is available.

### `TickNode`
```cpp
virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
```
* **Specifiers:** C++ override.
* **Parameters:** Owning tree, its `FTimerMem`, and frame delta (the deadline is based on world time).
* **Returns:** None.
* **Behavior:** Returns for an invalid negative deadline. At or after the deadline, sets the selected boolean key true. If looping, advances deadline by the currently resolved duration; otherwise sets deadline to `-1` and marks memory fired. The fired flag is not otherwise consulted by this implementation.

### `OnCeaseRelevant`
```cpp
virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
```
* **Specifiers:** C++ override.
* **Parameters:** Owning tree and its node-memory storage.
* **Returns:** None.
* **Behavior:** Cancels the deadline, clears the fired flag, and writes false to the selected key when a valid blackboard/key exists.

## Lifecycle & Usage Notes

The timer uses `UWorld::GetTimeSeconds()` and advances only through behavior-tree service ticks. The selected key is set/cleared only when the owner has a blackboard component and a selected key type. The implementation uses node memory as `FTimerMem`; the tree allocates it using `GetInstanceMemorySize`.

## Related
* [Timer System](limen-core-system-timer.md)
* [Quick Start](limen-core-quickstart-timer.md)