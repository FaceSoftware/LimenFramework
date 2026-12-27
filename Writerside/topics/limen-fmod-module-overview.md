# LimenFMOD

 | |
 :--- | :--- |
 **Plugin** | `LimenFMOD` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Module Class** | `FLimenFMODModule` (empty `StartupModule` / `ShutdownModule`) |

## Overview

`LimenFMOD` connects the FMOD Studio Unreal integration to Limen gameplay. It adds three things on top of the `FMODStudio` plugin:

* audio components and ambient sound actors that follow the Limen game mode's pause state;
* a footstep component that picks an FMOD event from the physical material under a character;
* a box volume that plays a 2D event while eligible actors overlap it, with priorities between intersecting volumes.

The module has no subsystem, manager, developer settings or Gameplay Tags. Each feature is a component or actor that you place or add yourself, and it lives and dies with that object.

## Systems

 System | Entry Point | Architecture | Quick Start |
 :--- | :--- | :--- | :--- |
 Pause-Aware Audio | `ULimenFMODAudioComponent` / `ALimenFMODAmbientSound` | [Architecture](limen-fmod-system-pause-aware-audio.md) | [Setup](limen-fmod-quickstart-pause-aware-audio.md) |
 Footstep Audio | `ULimenFMODStepAudioComponent` | [Architecture](limen-fmod-system-footstep-audio.md) | [Setup](limen-fmod-quickstart-footstep-audio.md) |
 Audio Volumes | `ALimenFMODAudioVolume` | [Architecture](limen-fmod-system-audio-volumes.md) | [Setup](limen-fmod-quickstart-audio-volumes.md) |

## Public Types

 Type | Header | System |
 :--- | :--- | :--- |
 [`ULimenFMODAudioComponent`](limen-fmod-api-ulimen-fmod-audio-component.md) | `Components/LimenFMODAudioComponent.h` | Pause-Aware Audio |
 [`ALimenFMODAmbientSound`](limen-fmod-api-alimen-fmod-ambient-sound.md) | `Components/LimenFMODAudioComponent.h` | Pause-Aware Audio |
 [`ULimenFMODStepAudioComponent`](limen-fmod-api-ulimen-fmod-step-audio-component.md) | `Components/LimenFMODStepAudioComponent.h` | Footstep Audio |
 [`FLimenFMODStepAudioData`](limen-fmod-api-flimen-fmod-step-audio-data.md) | `Components/LimenFMODStepAudioComponent.h` | Footstep Audio |
 [`ALimenFMODAudioVolume`](limen-fmod-api-alimen-fmod-audio-volume.md) | `Managers/LimenFMODAudioVolume.h` | Audio Volumes |
 [`FLimenFMODModule`](limen-fmod-api-flimen-fmod-module.md) | `LimenFMOD.h` | Module lifecycle |

## Dependencies

Plugin dependencies declared in `LimenFMOD.uplugin`: `FMODStudio` and `LimenCore`.

 Scope | Modules (from `LimenFMOD.Build.cs`) |
 :--- | :--- |
 Public | `Core`, `FMODStudio`, `LimenCore` |
 Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `PhysicsCore`, `LimenGameFramework` |

The public headers declare types derived from `CoreUObject` and `Engine` classes, but both are only private dependencies of this module. List them in your own `.Build.cs`.

`LimenGameFramework` is used only by the pause-aware component, to reach [`ALimenGameModeBase`](limen-game-framework-api-limen-game-mode-base.md). No public header exposes it.

## Automation Tests

The module ships development automation tests under `Private/Tests/`.

### Logic and lifecycle tests

 Test | Covers |
 :--- | :--- |
 `Limen.FMOD.Volumes.ActorFilter`, `Limen.FMOD.Volumes.TriggerFilter` | Allow-list matching by exact class; rejection of null and destroyed actors. |
 `Limen.FMOD.Volumes.OverlapTracking`, `Limen.FMOD.Volumes.OverlapBookkeeping` | Tracking and removal of lower-priority intersecting volumes. |
 `Limen.FMOD.Volumes.InvalidOverlap` | Pruning of expired weak references. |
 `Limen.FMOD.Volumes.DeferredCollisionLifecycle` | Collision is enabled on the next tick, and not after `EndPlay`. |
 `Limen.FMOD.Volumes.MultiComponentOverlap` | With real box overlaps, an actor stays tracked until its last component leaves or it is destroyed. |
 `Limen.FMOD.Volumes.Suppression` | Priority suppression in both registration orders, and its release when volumes empty or separate. |
 `Limen.FMOD.Volumes.VolumesDoNotTrigger` | Volumes are not counted as occupants unless their class is listed. |
 `Limen.FMOD.Steps.Distance` | Stride accumulation, overshoot, airborne travel and zero spacing. |
 `Limen.FMOD.Steps.Activation` | `Activate` / `Deactivate` state and ticking. |
 `Limen.FMOD.Steps.MaterialLookup` | Material-to-event lookup, including an explicit null-material entry. |
 `Limen.FMOD.WorldLifecycle` | The ambient sound actor begins and ends play without a game mode. |

### Runtime integration tests

These need a real FMOD runtime system and loaded banks, except where noted. Run them in PIE or with `-game`, without `-nosound`.

 Test | Covers |
 :--- | :--- |
 `LimenIntegration.Audio.FMOD.ComponentLifecycle` | Playback, parameters, stop, restart and `EndPlay` release. |
 `LimenIntegration.Audio.FMOD.VolumeLifecycle` | Volume playback, repeated overlap and `EndPlay` release. |
 `LimenIntegration.Audio.FMOD.Volumes.MultipleTriggers` | Playback continues until the last trigger actor leaves. |
 `LimenIntegration.Audio.FMOD.Volumes.PriorityPlayback` | Higher priority suppresses lower, then the lower one resumes. |
 `LimenIntegration.Audio.FMOD.Volumes.Suppression` | A suppressed or unoccupied lower volume does not start, and late volume registration stops one already playing. |
 `LimenIntegration.Audio.FMOD.Failures.MissingEventAndBank` | Missing event and bank handling. |
 `LimenIntegration.NoAudio.FMOD.RuntimeUnavailable` | No runtime system. Run separately with `-game -nosound`. |
 `LimenIntegration.AudioStress.FMOD.VolumeOverlapCycles` | Repeated volume overlap and destruction cycles. |
 `LimenIntegration.AudioStress.FMOD.PlayStopRestartDestroy` | Repeated emitter play, stop, restart and destroy cycles. |
 `LimenIntegration.AudioPerformance.FMOD.Emitters` | Baseline measurements for 1, 16, 64 and 128 emitters. |

The tests that resolve a real event use a default event GUID from the `BA_Level_AcousticSync_01` bank. Pass `-LimenAudioEventGuid=<GUID>` to use a different sustained event. `ComponentLifecycle` also requires that event to have a writable game-controlled parameter.

Apart from `MultiComponentOverlap`, the volume tests call the overlap handlers directly and do not test physics collision. No test covers pause following.
