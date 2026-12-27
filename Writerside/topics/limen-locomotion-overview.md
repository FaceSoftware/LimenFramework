# LimenLocomotion

 | |
 :--- | :--- |
 **Plugin** | `LimenCore` |
 **Module** | `LimenLocomotion` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Public Dependencies** | `Core`, `CoreUObject`, `Engine`, `AIModule`, `LimenCore` |
 **Private Dependencies** | `Slate`, `SlateCore`, `GameplayCameras`, `EngineCameras`, `NetCore`, `PhysicsCore` |

## Overview

`LimenLocomotion` provides three runtime building blocks for how a pawn moves, sounds and feels while moving:

- A `UCharacterMovementComponent` subclass with predicted and replicated sprint and slow walk, custom air strafing, crouch jumping and an optional surfing switch. A Behavior Tree task toggles sprint for AI.
- An audio component that plays footsteps chosen by the physical material under the pawn, paced by its speed, and reports loud steps to AI hearing.
- A camera shake source component that scales its shake with the pawn's speed.

The three systems do not reference each other. Step audio and camera shake read velocity from any `UPawnMovementComponent`, so they also work without `ULimenMovementComponent`.

The module class, `FLimenLocomotionModule`, has empty `StartupModule()` and `ShutdownModule()` implementations. The module declares no subsystems, developer settings, Gameplay Tags, log categories or console commands.

## Choosing a System

 Need | System |
 :--- | :--- |
 Sprint and slow walk that stay in sync between owning client and server, air strafing, or crouch jumping | [Movement](limen-locomotion-system-movement.md) |
 Surface-dependent footsteps that AI can hear | [Step Audio](limen-locomotion-system-step-audio.md) |
 Camera shake that grows with movement speed | [Camera Shake](limen-locomotion-system-camera-shake.md) |

## Systems

- [Movement](limen-locomotion-system-movement.md) — `ULimenMovementComponent`, `ULimenBTTask_SetFastMovement`
- [Step Audio](limen-locomotion-system-step-audio.md) — `ULimenStepAudioComponent`, `ULimenCharacterMovementAudioData`
- [Camera Shake](limen-locomotion-system-camera-shake.md) — `ULimenCameraShakeComponent`

## Quick Start

- [Movement](limen-locomotion-quickstart-movement.md)
- [Step Audio](limen-locomotion-quickstart-step-audio.md)
- [Camera Shake](limen-locomotion-quickstart-camera-shake.md)

## Public Types

 Type | Kind | Header | System |
 :--- | :--- | :--- | :--- |
 [`ULimenMovementComponent`](limen-locomotion-api-ulimen-movement-component.md) | Actor component | `Components/LimenMovementComponent.h` | [Movement](limen-locomotion-system-movement.md) |
 [`ULimenMovementComponent::EWalkModifier`](limen-locomotion-api-ewalk-modifier.md) | Plain C++ enum | `Components/LimenMovementComponent.h` | [Movement](limen-locomotion-system-movement.md) |
 [`ULimenMovementComponent::FWalkModifierUpdated`](limen-locomotion-api-fwalk-modifier-updated.md) | Native multicast delegate | `Components/LimenMovementComponent.h` | [Movement](limen-locomotion-system-movement.md) |
 [`FSavedMove_Limen`](limen-locomotion-api-fsaved-move-limen.md) | Plain C++ saved move | `Components/LimenMovementComponent.h` | [Movement](limen-locomotion-system-movement.md) |
 [`FNetworkPredictionData_Client_Limen`](limen-locomotion-api-fnetwork-prediction-data-client-limen.md) | Plain C++ prediction data | `Components/LimenMovementComponent.h` | [Movement](limen-locomotion-system-movement.md) |
 [`ULimenBTTask_SetFastMovement`](limen-locomotion-api-ulimen-bt-task-set-fast-movement.md) | Behavior Tree task | `BTTasks/LimenBTTask_SetFastMovement.h` | [Movement](limen-locomotion-system-movement.md) |
 [`ULimenStepAudioComponent`](limen-locomotion-api-ulimen-step-audio-component.md) | Audio component | `Components/LimenStepAudioComponent.h` | [Step Audio](limen-locomotion-system-step-audio.md) |
 [`ULimenCharacterMovementAudioData`](limen-locomotion-api-ulimen-character-movement-audio-data.md) | Data asset | `DataAssets/LimenCharacterMovementAudioData.h` | [Step Audio](limen-locomotion-system-step-audio.md) |
 [`ULimenCameraShakeComponent`](limen-locomotion-api-ulimen-camera-shake-component.md) | Camera shake source component | `Components/LimenCameraShakeComponent.h` | [Camera Shake](limen-locomotion-system-camera-shake.md) |
 [`FLimenLocomotionModule`](limen-locomotion-api-flimen-locomotion-module.md) | Module interface | `LimenLocomotion.h` | — |

## Consuming the Module

```csharp
PublicDependencyModuleNames.AddRange(new string[]
{
    "Core", "CoreUObject", "Engine", "AIModule",
    "LimenCore", "LimenLocomotion"
});
```

The `LimenCore` plugin enables the `GameplayCameras` and `EngineCameras` engine plugins that this module depends on.

<!-- TODO: verify engine compatibility. LimenCore.uplugin declares EngineAssociation 5.3, while BTTasks/LimenBTTask_SetFastMovement.h includes BehaviorTree/ValueOrBBKey.h, which appears to come from a newer engine version. -->

## Automation Tests

`Private/Tests/LimenLocomotionTests.cpp` is compiled when `WITH_DEV_AUTOMATION_TESTS` is set. It covers step audio only; the movement component, Behavior Tree task and camera shake have no tests in this module.

 Test | Covers |
 :--- | :--- |
 `Limen.Locomotion.StepAudio.UnorderedSpeedInterpolation` | Empty, unordered, boundary, single-key and negative-key speed curves. |
 `Limen.Locomotion.StepAudio.TickInterval` | The 32 Hz tick interval. |
 `Limen.Locomotion.StepAudio.MissingPerceptionAndMovement` | Playback without an AI perception system, after `EndPlay`, and on a component with no owner. |

Run them from the editor's automation window by filtering on `Limen.Locomotion`.
