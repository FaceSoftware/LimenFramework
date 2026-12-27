# ALimenAIControllerBase

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Header** | `#include "AIController/LimenAIControllerBase.h"` |
 **Inherits** | `AAIController` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenAIControllerBase` is a reusable AI controller that creates and owns a behavior-tree component, a blackboard component, and an AI perception component. It installs perception callbacks after component initialization and keeps per-target records split between currently sensed and remembered stimuli. Use it as the base for AI controllers that need access to those components or to the controller's latest perception results; assign it through the controlled pawn's `AIControllerClass` because `ALimenGameModeBase` does not select it as a default controller.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `BehaviorTreeComponent` | `TObjectPtr<UBehaviorTreeComponent>` | Created as the `BehaviourTreeComponent` default subobject | `EditDefaultsOnly, Category="Components"` | Brain component assigned to the inherited `BrainComponent`; runs the controller's behavior tree. |
| `BlackboardComponent` | `TObjectPtr<UBlackboardComponent>` | Created as the `BlackboardComponent` default subobject | `EditDefaultsOnly, Category="Components"` | Blackboard component assigned to the inherited `Blackboard`. |
| `Perception` | `TObjectPtr<UAIPerceptionComponent>` | Created as the `PerceptionComponent` default subobject | `EditDefaultsOnly, Category="Components"` | Perception component assigned to the inherited `PerceptionComponent`; its update and forgotten events feed the caches. |
| `MostRecentActiveStimulus` | `TOptional<FActorPerceptionUpdateInfo>` | Unset | Private, C++ only | Copy of the most recent successfully sensed perception update. |
| `ActiveStimuli` | `TMap<int32, FActorPerceptionUpdateInfo>` | Empty | Private, C++ only | Successful updates keyed by the perception `TargetId`. |
| `MostRecentRememberedStimulus` | `TOptional<FActorPerceptionUpdateInfo>` | Unset | Private, C++ only | Copy of the most recent unsuccessful-but-remembered update. |
| `RememberedStimuli` | `TMap<int32, FActorPerceptionUpdateInfo>` | Empty | Private, C++ only | Remembered updates keyed by the perception `TargetId`. |

## Functions

### `ALimenAIControllerBase`

```cpp
explicit ALimenAIControllerBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** `ObjectInitializer` — Unreal object initializer passed to `AAIController`.
* **Returns:** None.
* **Behavior:** Enables AI logic on possession and configures it to stop on unpossession. Creates the three default subobjects and assigns them to the corresponding inherited AI-controller component references.

### `PostInitializeComponents`

```cpp
virtual void PostInitializeComponents() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the superclass, then uniquely binds the controller's perception-update and target-forgotten handlers to `Perception`.

### `ResumeBrainLogic`

```cpp
UFUNCTION(BlueprintCallable)
void ResumeBrainLogic(const FString& Reason);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `Reason` — reason string forwarded to the brain component.
* **Returns:** None.
* **Behavior:** Calls `ResumeLogic(Reason)` when `GetBrainComponent()` is non-null; otherwise returns without effect.

### `PauseBrainLogic`

```cpp
UFUNCTION(BlueprintCallable)
void PauseBrainLogic(const FString& Reason);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `Reason` — reason string forwarded to the brain component.
* **Returns:** None.
* **Behavior:** Calls `PauseLogic(Reason)` when a brain component exists; otherwise returns without effect.

### `GetMostRecentActiveStimulus`

```cpp
const FActorPerceptionUpdateInfo* GetMostRecentActiveStimulus() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Pointer to the cached successful update, or `nullptr` when no successful update has been recorded.
* **Behavior:** Returns a pointer into the controller's optional cache; subsequent cache updates can replace the stored value.

### `GetMostRecentRememberedStimulus`

```cpp
const FActorPerceptionUpdateInfo* GetMostRecentRememberedStimulus() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Pointer to the cached remembered update, or `nullptr` when no remembered update is available.
* **Behavior:** Returns a pointer into the controller's optional cache. A forgotten-target callback can reset this cache.

### `BeginPlay`

```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override, protected.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls only `AAIController::BeginPlay`; this implementation adds no additional startup work.

### `TargetPerceptionInfoUpdated`

```cpp
UFUNCTION()
virtual void TargetPerceptionInfoUpdated(const FActorPerceptionUpdateInfo& UpdateInfo);
```
* **Specifiers:** `UFUNCTION`, protected, virtual.
* **Parameters:** `UpdateInfo` — perception update whose `TargetId` identifies the target and whose stimulus indicates whether sensing succeeded.
* **Returns:** None.
* **Behavior:** On a successful stimulus, stores it as the latest active update, removes any remembered entry for that ID, and adds/updates `ActiveStimuli`. On a failed-but-retained stimulus, stores it as the latest remembered update, removes the active entry, and adds/updates `RememberedStimuli`.

### `TargetPerceptionForgotten`

```cpp
UFUNCTION()
virtual void TargetPerceptionForgotten(AActor* Actor);
```
* **Specifiers:** `UFUNCTION`, protected, virtual.
* **Parameters:** `Actor` — forgotten target.
* **Returns:** None.
* **Behavior:** Removes remembered entries whose weak target resolves to `Actor` or is already null. It also resets the latest remembered cache when it refers to that actor or its weak target is no longer valid. It does not remove an entry from `ActiveStimuli`.

### `GetActorStimuliChecked`

```cpp
const FActorPerceptionUpdateInfo& GetActorStimuliChecked(const AActor* Actor) const;
```
* **Specifiers:** C++ only, protected.
* **Parameters:** `Actor` — target to find in the active and remembered caches.
* **Returns:** Reference to the cached update.
* **Behavior:** Delegates to `GetActorStimuli` and uses `checkf` if no cached stimulus exists; callers must ensure the target has a recorded update.

### `GetActorStimuli`

```cpp
const FActorPerceptionUpdateInfo* GetActorStimuli(const AActor* Actor) const;
```
* **Specifiers:** C++ only, protected.
* **Parameters:** `Actor` — target to search for; null is accepted and produces no match.
* **Returns:** Pointer to the first matching active or remembered update, or `nullptr`.
* **Behavior:** Compares the target actor against weak targets in the active map first, then the remembered map. The returned pointer refers to a map value and can be invalidated by cache mutation.

### `GetBehaviourTree`

```cpp
UBehaviorTree* GetBehaviourTree() const;
```
* **Specifiers:** C++ only, protected.
* **Parameters:** None.
* **Returns:** The current tree from `BehaviorTreeComponent`.
* **Behavior:** Calls `GetCurrentTree()` on the component created by this controller's constructor.

## Delegates & Events

This class declares no public delegates. It binds its two protected perception handlers to `UAIPerceptionComponent` events in `PostInitializeComponents`.

## Lifecycle & Usage Notes

The component subobjects are constructed with the controller; event bindings are installed in `PostInitializeComponents`. Perception callbacks maintain mutually exclusive active and remembered entries for each target ID. Cache getters expose pointers/references to internal storage, so do not retain them across perception updates or target-forgotten notifications. Brain pause/resume calls are safe when the brain pointer is absent; the per-target checked getter asserts when no stimulus exists.

```cpp
if (const FActorPerceptionUpdateInfo* Stimulus = Controller->GetMostRecentActiveStimulus())
{
    AActor* SeenActor = Stimulus->Target.Get();
}
```

## Related
* [AI Controller System](limen-game-framework-system-ai-controller.md)
* [Quick Start: AI Controller](limen-game-framework-quickstart-ai-controller.md)
* [Module Overview](limen-game-framework-overview.md)