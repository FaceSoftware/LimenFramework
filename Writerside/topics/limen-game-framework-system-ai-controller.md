# AI Controller

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Entry Point** | `ALimenAIControllerBase` |
 **Dependencies** | `Core`, `Engine`, `AIModule` |

## Overview & Problem Solved

`ALimenAIControllerBase` saves each AI from repeating the same setup. It creates the behavior tree, blackboard and perception components, listens to perception updates, and sorts the results into **active** stimuli (currently sensed) and **remembered** stimuli (lost but not yet forgotten).

It does not choose a behavior tree or configure any senses. A subclass, in C++ or Blueprint, must do both.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenAIControllerBase`](limen-game-framework-api-limen-ai-controller-base.md) | AI controller with stimulus caches. |
 `UBehaviorTreeComponent` | `BehaviorTreeComponent`, also assigned as `BrainComponent`. |
 `UBlackboardComponent` | `BlackboardComponent`, also assigned as `Blackboard`. |
 `UAIPerceptionComponent` | `Perception`, also assigned as `PerceptionComponent`. |
 `FActorPerceptionUpdateInfo` | Cached update: target identifier, target actor and stimulus. |
 `FPerceptionInstigatorId` | Alias of `int32` used as the cache key. |

## Lifecycle & Data Flow

### Initialization

The constructor sets `bStartAILogicOnPossess = true` and `bStopAILogicOnUnposses = true`, then creates the three components.

`PostInitializeComponents` binds `OnTargetPerceptionForgotten` and `OnTargetPerceptionInfoUpdated`.

`BeginPlay` only calls the parent implementation.

### Runtime Execution

**Perception update (`TargetPerceptionInfoUpdated`)**

 Stimulus Result | Effect |
 :--- | :--- |
 Successfully sensed | Sets the most recent active stimulus, removes the target from the remembered cache, stores it in the active cache. |
 Not sensed | Sets the most recent remembered stimulus, removes the target from the active cache, stores it in the remembered cache. |

**Forgetting (`TargetPerceptionForgotten`)**

Removes remembered entries whose actor matches the forgotten one or is no longer valid. It also clears the most recent remembered stimulus under the same condition. The engine only reports forgotten targets when stale-actor forgetting is enabled for the AI system and senses have a maximum age.

**Queries**

 Function | Access | Returns |
 :--- | :--- | :--- |
 `GetMostRecentActiveStimulus()` | Public | Pointer to the last successful update, or `nullptr` if there has never been one. |
 `GetMostRecentRememberedStimulus()` | Public | Pointer to the last unsuccessful update, or `nullptr`. |
 `GetActorStimuli(Actor)` | Protected | The actor's active entry, else its remembered entry, else `nullptr`. |
 `GetActorStimuliChecked(Actor)` | Protected | The same, but asserts when nothing is cached. |
 `GetBehaviourTree()` | Protected | The tree currently set on the behavior component. |

**Brain control**

`PauseBrainLogic(Reason)` and `ResumeBrainLogic(Reason)` (`BlueprintCallable`) forward to the brain component when one exists.

### Teardown

The engine stops AI logic on unpossession because of `bStopAILogicOnUnposses`. The stimulus caches are not cleared on unpossession.

## Decoupling & Extension Points

 Extension Point | Purpose |
 :--- | :--- |
 `TargetPerceptionInfoUpdated` | Virtual; push results into the blackboard. Call `Super` to keep the caches correct. |
 `TargetPerceptionForgotten` | Virtual; clear blackboard data. Call `Super`. |
 `Perception` | `EditDefaultsOnly`; configure senses per subclass. |
 `RunBehaviorTree` (engine) | Run any tree asset on the pre-created components. |

## Limitations & Edge Cases

* **One entry per target, not per sense.** With several senses, the latest result wins. Losing sight moves an actor to remembered even if another sense still detects it.
* **Most recent values are not cross-cleared.** The most recent active stimulus stays set after the target is lost, and the most recent remembered stimulus stays set after the target is sensed again. Check the actor with `GetActorStimuli` when current state matters.
* **Active entries are not forgotten.** `TargetPerceptionForgotten` only edits remembered data.
* **Do not hold the returned pointers.** The next perception update can overwrite or move the data.
* **C++ only queries.** The stimulus queries are not exposed to Blueprint.

## Related

* [Quick Start: AI Controller](limen-game-framework-quickstart-ai-controller.md)
* [Module Overview](limen-game-framework-overview.md)
