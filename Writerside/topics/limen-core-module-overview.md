# LimenCore Module

`LimenCore` is the runtime module of the [Limen Core](limen-core-overview.md) plugin that holds general-purpose gameplay, input, camera, math, rendering, threading, networking, and utility code. It loads in the `PostConfigInit` phase.

## Dependencies

 Visibility | Modules |
 :--- | :--- |
 Public | `Core`, `RenderCore`, `Renderer`, `Engine`, `AIModule`, `EnhancedInput`, `LevelSequence` |
 Private | `CoreUObject`, `EngineSettings`, `Slate`, `SlateCore`, `NavigationSystem`, `UMG`, `RHICore`, `RHI`, `InputCore`, `NetCore`, `CinematicCamera` |

Add the module to your own `.Build.cs`:

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "LimenCore" });
```

<note>

Private dependencies are not passed on to your module. If your code uses types from them, such as `UMG`, `InputCore`, `Slate`, or `NetCore` types, add those modules yourself. Some public headers also use Gameplay Tags, while `GameplayTags` is not listed in `LimenCore.Build.cs`. Each Quick Start lists what its example needs.

</note>

## Module Startup

`StartupModule` maps the virtual shader directory `/LimenCore` to `Plugins/LimenFramework/LimenCore/Shaders` under the project directory. In builds with automation tests it also flushes rendering commands and collects garbage after each test whose name starts with `Limen.`. See [Core Utilities](limen-core-system-core-utilities.md).

## Systems

 System | What it covers | Quick Start |
 :--- | :--- | :--- |
 [Gameplay Framework](limen-core-system-gameplay-framework.md) | Replicated actors that can leave and rejoin gameplay, and a manager that receives actors by Gameplay Tag. | [Quick Start](limen-core-quickstart-gameplay-framework.md) |
 [Timer](limen-core-system-timer.md) | A replicated stopwatch component and a behavior tree countdown service. | [Quick Start](limen-core-quickstart-timer.md) |
 [Command](limen-core-system-command.md) | A local component that broadcasts named commands with arguments. | [Quick Start](limen-core-quickstart-command.md) |
 [Actor Interfaces](limen-core-system-actor-interfaces.md) | Blueprint-implemented interfaces for toggling and animating objects. | [Quick Start](limen-core-quickstart-actor-interfaces.md) |
 [Camera](limen-core-system-camera.md) | A camera component with tilt, rotation inertia, zoom targets, and depth-of-field settings. | [Quick Start](limen-core-quickstart-camera.md) |
 [Input](limen-core-system-input.md) | Key waiting, raw viewport input, widget interaction, and a toggle trigger placeholder. | [Quick Start](limen-core-quickstart-input.md) |
 [Spatial Sensing](limen-core-system-spatial-sensing.md) | Cone-of-vision and on-screen visibility checks for registered actors. | [Quick Start](limen-core-quickstart-spatial-sensing.md) |
 [Grid & Placement](limen-core-system-grid-placement.md) | A grid index template, a child-actor grid spawner, and snap anchors. | [Quick Start](limen-core-quickstart-grid-placement.md) |
 [Math and String Utilities](limen-core-system-math-and-string.md) | Math queries, angle and direction helpers, string helpers, and decimal string arithmetic. | [Quick Start](limen-core-quickstart-math-and-string.md) |
 [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md) | Video option wrappers and shader pipeline cache batching modes. | [Quick Start](limen-core-quickstart-graphics-and-pso.md) |
 [Threading](limen-core-system-threading.md) | A lambda-backed runnable, a thread factory, and a lock-guarded array. | [Quick Start](limen-core-quickstart-threading.md) |
 [Replication Helpers](limen-core-system-replication.md) | RPC-capable `UObject` subobjects, net-role helpers, and fast array traits. | [Quick Start](limen-core-quickstart-replication.md) |
 [Type Registry & Polymorphic Data](limen-core-system-type-data.md) | Per-process type IDs and a serializable single-value container. | [Quick Start](limen-core-quickstart-type-data.md) |
 [Core Utilities](limen-core-system-core-utilities.md) | Logging, Blueprint statics, helpers, soft pointer, shared constants, and module startup. | [Quick Start](limen-core-quickstart-core-utilities.md) |

## API Reference

 Type | Reference |
 :--- | :--- |
 `UBTService_Timer` | [Behavior tree timer service](limen-core-api-bt-service-timer.md) |
 `EDynamicParameterType` | [Dynamic parameter value type](limen-core-api-e-dynamic-parameter-type.md) |
 `EBPQualityLevel` | [Scalability preset](limen-core-api-e-bp-quality-level.md) |
 `EDirection3D` | [Axis direction enum](limen-core-api-e-direction-3d.md) |
 `ELimenComparisonOperator` | [Comparison operator enum](limen-core-api-e-limen-comparison-operator.md) |
 `ELimenMaterialParameterType` | [Material parameter type](limen-core-api-e-limen-material-parameter-type.md) |
 `ELogType` | [Logging severity enum](limen-core-api-e-log-type.md) |
 `EMinimalWorldTypes` | [World type enum](limen-core-api-e-minimal-world-types.md) |
 `EQualityLevel` | [Engine quality level enum](limen-core-api-e-quality-level.md) |
 `ETiltFunction` | [Camera tilt function enum](limen-core-api-e-tilt-function.md) |
 `FConeData` | [Cone geometry data](limen-core-api-f-cone-data.md) |
 `FLimenStringNumber` | [Decimal number value](limen-core-api-f-limen-string-number.md) |
 `FQualityLevelData` | [Quality level display data](limen-core-api-f-quality-level-data.md) |
 `FResolutionData` | [Resolution display data](limen-core-api-f-resolution-data.md) |
 `FWindowModeData` | [Window mode display data](limen-core-api-f-window-mode-data.md) |
 `FBPQualityLevels` | [Scalability settings snapshot](limen-core-api-fbp-quality-levels.md) |
 `FLimenCoreModule` | [Module lifecycle implementation](limen-core-api-flimen-core-module.md) |
 `FLimenDynamicParameter` | [Dynamic parameter metadata](limen-core-api-flimen-dynamic-parameter.md) |
 `FLimenMaterialParameter` | [Named material parameter value](limen-core-api-flimen-material-parameter.md) |
 `FLimenMaterialParameter::TAlwaysFalse` | [Material parameter compile-time false trait](limen-core-api-flimen-material-parameter-t-always-false.md) |
 `FLimenMaterialParameterList` | [Material parameter collection](limen-core-api-flimen-material-parameter-list.md) |
 `FLimenPolymorphicData` | [Type-erased value container](limen-core-api-flimen-polymorphic-data.md) |
 `FLimenPSOCompiler` | [PSO batching controller](limen-core-api-flimen-pso-compiler.md) |
 `FLimenPSOCompiler::EContext` | [PSO batching context](limen-core-api-flimen-pso-compiler-e-context.md) |
 `FLimenSoftObjectPtr` | [Soft object pointer wrapper](limen-core-api-flimen-soft-object-ptr.md) |
 `FLimenTypeRegistry` | [Runtime type ID registry](limen-core-api-flimen-type-registry.md) |
 `FRotator_NetQuantize` | [Quantized rotator](limen-core-api-frotator-net-quantize.md) |
 `FThreadedFunction` | [Lambda-backed runnable](limen-core-api-fthreaded-function.md) |
 `FThreadingStatics` | [Thread factory helpers](limen-core-api-fthreading-statics.md) |
 `ILimenAnimatedActor` | [Animation interface](limen-core-api-ilimen-animated-actor.md) |
 `ILimenToggle` | [Toggle interface](limen-core-api-ilimen-toggle.md) |
 `ULimenAnchorPointComponent` | [Anchor point component](limen-core-api-limen-anchor-point-component.md) |
 `ULimenCameraComponent` | [Camera component](limen-core-api-limen-camera-component.md) |
 `ULimenCommandComponent` | [Command broadcast component](limen-core-api-limen-command-component.md) |
 `ULimenConeTraceComponent` | [Cone tracking component](limen-core-api-limen-cone-trace-component.md) |
 `ULimenCoreStatics` | [Core Blueprint helpers](limen-core-api-limen-core-statics.md) |
 `ULimenFastScreenVisibilityChecker` | [Screen visibility component](limen-core-api-limen-fast-screen-visibility-checker.md) |
 `ULimenGameViewportClient` | [Viewport input broadcaster](limen-core-api-limen-game-viewport-client.md) |
 `ELimenGameplayActorState` | [Gameplay actor state enum](limen-core-api-limen-gameplay-actor-state.md) |
 `ALimenGameplayActor` | [Gameplay actor base](limen-core-api-limen-gameplay-actor.md) |
 `ALimenGameplayManager` | [Gameplay manager base](limen-core-api-limen-gameplay-manager.md) |
 `ULimenGraphicSettingsLibrary` | [Graphics settings Blueprint library](limen-core-api-limen-graphic-settings-library.md) |
 `ULimenGridSpawner` | [Grid spawner component](limen-core-api-limen-grid-spawner.md) |
 `ULimenInputTriggerToggle` | [Toggle input trigger](limen-core-api-limen-input-trigger-toggle.md) |
 `ULimenListenForKeyInput` | [Async key input listener](limen-core-api-limen-listen-for-key-input.md) |
 `ULimenMaterialParameterHelper` | [Material parameter Blueprint helpers](limen-core-api-limen-material-parameter-helper.md) |
 `ULimenMath` | [Math Blueprint library](limen-core-api-limen-math.md) |
 `ULimenReplicatedUObject` | [Replicated UObject base](limen-core-api-limen-replicated-uobject.md) |
 `ULimenSnapAnchorComponent` | [Snap anchor component](limen-core-api-limen-snap-anchor-component.md) |
 `ULimenString` | [String Blueprint library](limen-core-api-limen-string.md) |
 `ULimenTimerComponent` | [Replicated timer component](limen-core-api-limen-timer-component.md) |
 `ULimenWidgetInteractionComponent` | [Widget interaction component](limen-core-api-limen-widget-interaction-component.md) |
 `FPair` | [Two-float pair](limen-core-api-pair.md) |
 `TAlwaysFalse` | [Compile-time false trait](limen-core-api-t-always-false.md) |
 `TAtomicArray` | [Lock-guarded array](limen-core-api-t-atomic-array.md) |
 `TGridArray` | [Two-dimensional grid array](limen-core-api-tgrid-array.md) |
 `TLimenTickable` | [World-tick callback template](limen-core-api-t-limen-tickable.md) |
 `ULimenAnimatedActor` | [Animation interface reflection type](limen-core-api-ulimen-animated-actor.md) |
 `ULimenToggle` | [Toggle interface reflection type](limen-core-api-ulimen-toggle.md) |
