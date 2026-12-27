# LimenMirrors

 | |
 :--- | :--- |
 **Plugin** | `LimenCore` (Limen Core 1.0, beta, engine association 5.3) |
 **Module** | `LimenMirrors` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |

## Overview

`LimenMirrors` provides a mirror actor that renders a reflection with a scene capture. It contributes:

* An actor, `ALimenSceneCaptureMirror`, with a mirror mesh, a capture pivot, and a `USceneCaptureComponent2D`. Each tick it resizes the render target to the game viewport and places the capture at the reflection of the player camera.

The module supplies the camera math and the component setup. It does **not** set a mirror mesh, a material, or a render target in code; you assign all three. It contains no subsystem, component class, interface, delegate, Gameplay Tag, developer settings class, or console command.

The module class, `FLimenMirrorsModule`, has empty `StartupModule()` and `ShutdownModule()` implementations.

## Dependencies

From `LimenMirrors.Build.cs`:

 Visibility | Modules |
 :--- | :--- |
 Public | `Core`, `LimenCore` |
 Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore` |

`LimenCore` supplies the base class, [`ALimenGameplayActor`](limen-core-api-limen-gameplay-actor.md). `Slate` and `SlateCore` are listed, but none of the module's source files use them.

## Systems

 System | Purpose | Guides |
 :--- | :--- | :--- |
 Scene Capture Mirror | Renders the reflected view of the player camera onto a mirror mesh. | [Architecture](limen-mirrors-system-scene-capture-mirror.md), [Quick Start](limen-mirrors-quickstart-scene-capture-mirror.md) |

## Public Types

 Type | Header | Exported | System |
 :--- | :--- | :--- | :--- |
 [`FLimenMirrorsModule`](limen-mirrors-api-flimen-mirrors-module.md) | `LimenMirrors.h` | No | Module entry point |
 [`ALimenSceneCaptureMirror`](limen-mirrors-api-alimen-scene-capture-mirror.md) | `Actors/LimenSceneCaptureMirror.h` | No | Scene Capture Mirror |

Neither type is declared with `LIMENMIRRORS_API`. In modular builds, such as editor builds, C++ code in another module cannot link against them. Use `ALimenSceneCaptureMirror` through a Blueprint subclass, or load its class by path as shown in the [Quick Start](limen-mirrors-quickstart-scene-capture-mirror.md#2-core-usage).

## Automated Test

`Private/Tests/LimenMirrorTests.cpp` is compiled when `WITH_DEV_AUTOMATION_TESTS` is set. It registers `Limen.Mirrors.Capture.HeadlessAndCameraLifecycle`.

 Covered | Not covered |
 :--- | :--- |
 Component attachment, clip plane values, positive target size without a viewport, missing camera manager, FOV propagation, reflected capture location (unscaled and scaled mirror), destroyed controller, capture release on actor destroy | Capture rotation, resizing to a viewport size, material binding in `BeginPlay`, rendered output |
