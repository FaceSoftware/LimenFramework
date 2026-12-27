# LimenAI Module

`LimenAI` is a runtime module in the [Limen](limen-overview.md) plugin and loads in the `Default` phase. It adds AI building blocks on top of Unreal's `AIModule`: a custom AI Perception sense that probes for open space around a listener, and Behavior Tree tasks and services for movement, targeting, and doors. It declares no subsystem, manager, or component of its own. Your AI controllers, perception components, and Behavior Tree assets drive everything in it.

## Dependencies

| Visibility | Modules |
| :--- | :--- |
| Public | `Core`, `AIModule` |
| Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `NavigationSystem`, `LimenCore`, `LimenDoors`, `LimenInteraction`, `Limen`, `LimenAbilitySystem` |

Add the module to your own `.Build.cs`:

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "LimenAI", "AIModule", "Core", "CoreUObject", "Engine" });
```

Private dependencies are not re-exported. Add every module that your own code uses directly, such as `LimenInteraction` when you create the interaction component that the door nodes need.

The sources include no Slate headers. The headers they include from other Limen modules are:

| Header | Module |
| :--- | :--- |
| `BlueprintLibraries/LimenMath.h` | `LimenCore` |
| `Components/Interaction/LimenInteractionComponent.h` | `LimenInteraction` |
| `Components/Interaction/LimenProximityInteractionComponent.h` | `LimenInteraction` |
| `Doors/LimenDoorBase.h` | `LimenDoors` |

`Limen.uplugin` enables the `LimenCore` and `LimenInteraction` plugins. `LimenDoors` is documented under the [LimenInteraction](limen-interaction-overview.md) plugin and `LimenAbilitySystem` under the [LimenCore](limen-core-overview.md) plugin.

<!-- TODO: module ownership is taken from the documentation tree and was not verified against those modules' sources -->
<!-- TODO: verify whether the Limen and LimenAbilitySystem dependencies are needed; no LimenAI source visibly uses them -->

## Module Startup

`FLimenAIModule::StartupModule()` and `FLimenAIModule::ShutdownModule()` are empty. The module registers no sense, node, or delegate by hand. Unreal's reflection system discovers the sense, sense configuration, and Behavior Tree node classes.

## Systems

| System | What it covers | Quick Start |
| :--- | :--- | :--- |
| [Exposure Sense](limen-ai-system-exposure-sense.md) | AI Perception sense that traces radial rays from each listener's eyes, periodically or on demand, and reports the directions that stay open. | [Quick Start](limen-ai-quickstart-exposure-sense.md) |
| [Movement & Targeting](limen-ai-system-movement-and-targeting.md) | Behavior Tree nodes that chase a player, move away from an actor, copy an actor's location, and set gameplay focus. | [Quick Start](limen-ai-quickstart-movement-and-targeting.md) |
| [Door Interaction](limen-ai-system-door-interaction.md) | Behavior Tree tasks that find the closest door in interaction range and open it. | [Quick Start](limen-ai-quickstart-door-interaction.md) |

## API Reference

### Exposure Sense

* [FExposureSenseEvent](limen-ai-api-f-exposure-sense-event.md)
* [ULimenAISenseConfig_Exposure](limen-ai-api-ulimen-aisense-config-exposure.md)
* [ULimenAISenseEvent_Exposure](limen-ai-api-ulimen-aisense-event-exposure.md)
* [ULimenAISense_Exposure](limen-ai-api-ulimen-aisense-exposure.md)

### Movement & Targeting

* [UBTService_GetActorLocation](limen-ai-api-ubtservice-get-actor-location.md)
* [ULimenBTService_SetFocus](limen-ai-api-ulimen-btservice-set-focus.md)
* [UChasePlayer](limen-ai-api-uchase-player.md)
* [UMoveAwayFromActor](limen-ai-api-umove-away-from-actor.md)

### Door Interaction

* [UFindClosestDoor](limen-ai-api-ufind-closest-door.md)
* [UOpenDoor](limen-ai-api-uopen-door.md)

### Module

* [FLimenAIModule](limen-ai-api-flimen-ai-module.md)

## Behavior to Know About

Read these before using the module. Each system page has the details.

* A reported exposure event only forces a scan. Its location and magnitude have no effect, and every listener is rescanned.
* The Exposure Sense skips a listener that has no pawn at scan time.
* `UMoveAwayFromActor` returns `Succeeded` when the move request is accepted, not when the pawn arrives.
* `UOpenDoor` returns `Succeeded` when it has called the door, without checking that the door opened. It fails for a door that is already open.

## Automation Tests

`Private/Tests/LimenAITests.cpp` is compiled only with `WITH_DEV_AUTOMATION_TESTS`. It selects the application context flag by engine version, with separate forms for versions before 5.5 and from 5.5 on.

| Test | What it checks |
| :--- | :--- |
| `Limen.AI.Exposure.EventValidity` | Which exposure event payloads are valid. |
| `Limen.AI.Exposure.EventLifecycle` | Queuing, rejection, and release of exposure events, with and without a world. |
| `Limen.AI.BehaviorTree.MissingContext` | Tasks fail, and the location service does nothing, without a controller or initialized blackboard. |
| `Limen.AI.BehaviorTree.LocationLifecycle` | The location service updates and clears its output as the target changes. |
| `Limen.AI.BehaviorTree.TaskFailures` | Failure paths of the four tasks. |

The tests do not cover a successful ray scan, the periodic scan schedule, a successful move or chase, the chase abort, a successful door search or opening, or the focus service.
