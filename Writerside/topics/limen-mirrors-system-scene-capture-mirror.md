# Scene Capture Mirror

 | |
 :--- | :--- |
 **Module** | `LimenMirrors` |
 **Entry Point** | `ALimenSceneCaptureMirror` (placed or spawned actor) |
 **Dependencies** | `Core`, `LimenCore` (public); `CoreUObject`, `Engine`, `Slate`, `SlateCore` (private) |

## Overview & Problem Solved

A mirror has to show the scene from a viewpoint that moves with the player. `ALimenSceneCaptureMirror` does this with a second camera: a `USceneCaptureComponent2D` that it moves to the reflection of the player camera every tick. The capture writes to a render target, and a material on the mirror mesh displays that texture.

Use it for a flat mirror seen by one local player. Each mirror renders the scene an additional time, so it is not suited to large numbers of mirrors, curved surfaces, or split-screen (see [Limitations](#limitations-edge-cases)).

The system is a single actor. There is no subsystem or manager, and mirrors do not know about each other.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenSceneCaptureMirror`](limen-mirrors-api-alimen-scene-capture-mirror.md) | Owns the components, binds the render target to the material, and resizes the target and moves the capture every tick. |
 [`ALimenGameplayActor`](limen-core-api-limen-gameplay-actor.md) | Base class from `LimenCore`. Enables ticking and replication, and adds the remove from and add to gameplay states. |
 `USceneCaptureComponent2D` | Engine component that renders the reflected view into its `TextureTarget`. |
 `UTextureRenderTarget2D` | Holds the captured image. Not created by the actor. |
 `UMaterialInstanceDynamic` | Must be on slot 0 of the mirror mesh for the actor to assign the render target. Not created by the actor. |

The mirror's constructor does not set `PrimaryActorTick.bCanEverTick`, so the per-tick update relies on the base class to enable ticking.

<!-- TODO: verify the ALimenGameplayActor behavior described on this page (ticking, replication, gameplay removal, Blueprintable); its source is outside the LimenMirrors module -->

### Component hierarchy

The constructor builds this hierarchy from default subobjects:

```text
Root                  USceneComponent (root component)
└─ MirrorMesh         UStaticMeshComponent (no mesh assigned)
   └─ SceneCapturePivot   USceneComponent
      └─ SceneCapture     USceneCaptureComponent2D (bEnableClipPlane = true)
```

### Configurable values

 Property | Type | Default | Specifiers | Effect |
 :--- | :--- | :--- | :--- | :--- |
 `SceneCapture` | `TObjectPtr<USceneCaptureComponent2D>` | Default subobject | `EditDefaultsOnly, BlueprintReadOnly` | Supplies `TextureTarget` and the engine capture settings. |
 `SceneCapturePivot` | `TObjectPtr<USceneComponent>` | Default subobject | `EditDefaultsOnly, BlueprintReadOnly` | Defines the clip plane position and normal. Parent of the capture. |
 `MirrorMesh` | `TObjectPtr<UStaticMeshComponent>` | Default subobject | `EditDefaultsOnly, BlueprintReadOnly` | Visible surface. Its transform defines the mirror plane. |
 `RenderTargetMaterialParameterName` | `FName` | `Texture` | `EditDefaultsOnly, BlueprintReadOnly` | Texture parameter that receives the render target. |
 `ClipPlaneOffset` | `float` | `-3.0` | `EditAnywhere, BlueprintReadOnly` | Signed distance of the clip plane from the pivot, along the pivot's forward vector. |

All of these are protected. The class declares no `BlueprintCallable` functions and no delegates.

The private members `LocalPlayerController`, `CachedViewportSize`, and `CachedFOV` cache per-tick state. `FLimenMirrorTestAccess` is a friend so the automation test can reach the components.

## Lifecycle & Data Flow

### 1. Construction

The constructor sets the two defaults (`Texture` and `-3`), creates the components, and enables the clip plane. All other capture settings keep their engine defaults.

### 2. BeginPlay

1. `Super::BeginPlay()` runs. This includes the Blueprint **Event BeginPlay** of a subclass.
2. The actor casts `MirrorMesh->GetMaterial(0)` to `UMaterialInstanceDynamic`.
3. If the cast succeeds, it sets `RenderTargetMaterialParameterName` to the current `SceneCapture->TextureTarget`.

The binding happens **once**. If slot 0 holds a plain material or a constant material instance, nothing is bound and nothing is logged. A dynamic instance or render target assigned after `BeginPlay` is not picked up; you must set the parameter yourself.

Because step 1 comes first, a Blueprint subclass can create the dynamic instance and the render target in **Event BeginPlay** or the Construction Script.

### 3. Tick

Each tick calls `Super::Tick()` and then runs these steps in order. The first two do not need a player controller.

**Render target size.** The actor reads `GEngine->GameViewport->GetViewportSize()`. If a `TextureTarget` is assigned and both dimensions are positive, it calls `TextureTarget->ResizeTarget()` with the rounded size.

`ResizeTarget()` is an engine function that reallocates the texture only when the requested size differs from the target's current size. The comparison is against the target itself, so a render target swapped in at runtime is resized on the next tick. Without a game viewport, for example on a dedicated server, the target keeps its size.

The actor also stores the size in `CachedViewportSize`, but nothing reads it.

**Clip plane.** While `bEnableClipPlane` is set:

```cpp
ClipPlaneBase   = PivotLocation + PivotForward * ClipPlaneOffset;
ClipPlaneNormal = PivotForward;
```

The plane stops objects behind the mirror from blocking the capture. With the default offset of `-3`, it sits 3 units behind the pivot. The offset is in world units and does not scale with the actor.

**Player controller.** If the cached weak pointer is invalid, the actor takes `GetWorld()->GetFirstPlayerController()`. Without a controller and a `PlayerCameraManager`, the remaining steps are skipped and the capture keeps its last transform and FOV.

**Field of view.** When `GetFOVAngle()` differs from the cached value, it is copied to `SceneCapture->FOVAngle`. A `FOVAngle` changed by other code is therefore overwritten only after the camera FOV next changes.

**Reflected transform.**

1. Take the `MirrorMesh` world transform and replace its scale with `(1, 1, 1)`.
2. Convert the camera location into that space and negate `X`.
3. Convert the camera rotation into that space and call `Clamp()`.
4. Set `Yaw = -(Yaw + 180)` and `Roll = -Roll`. Pitch is unchanged.
5. Convert both back to world space with the same unscaled transform, and apply them with `SceneCapture->SetWorldLocationAndRotation()`.

This means:

* The mirror plane is the local **YZ plane** of `MirrorMesh`, through the component origin. Local **+X** is the side the mirror faces.
* Actor and component scale do not move the capture. The mesh can be scaled, as long as its reflective face stays on the component origin.
* The capture is placed in world space, so the relative transform of `SceneCapturePivot` does not affect the viewpoint. It still affects the clip plane.

### 4. Teardown

The class has no `EndPlay` override and registers no delegates or timers. The components are released with the actor. The controller is held weakly, and a destroyed controller is replaced on a later tick.

## Decoupling & Extension Points

The actor depends on the engine camera manager and material system only. You do not need to register it anywhere.

 Extension point | How to use it |
 :--- | :--- |
 Blueprint subclass | The base class is `Blueprintable`. Assign the mesh, material, and render target on the inherited components. |
 `RenderTargetMaterialParameterName` | Match a material that uses a different parameter name. |
 `ClipPlaneOffset` | Move the clip plane, per class or per placed instance. |
 `SceneCapture` settings | Configure capture source, hidden components, show flags, and capture frequency. The actor overwrites `FOVAngle`, the world location and rotation, and, while `bEnableClipPlane` is set, the clip plane base and normal. |
 `SceneCapture->bEnableClipPlane` | Clear it to stop the actor from updating the clip plane, and to capture without clipping. |
 `Tick` override | C++ subclasses inside this module only, because the class is not exported. |

The module has no interface or `BlueprintNativeEvent` for replacing the reflection math.

## Limitations & Edge Cases

* **One viewpoint.** Only the first player controller is used. In split-screen, every player sees the reflection computed for that controller, and the target takes the size of the whole viewport.
* **Resolution follows the viewport.** There is no resolution scale or cap, and an authored render target size is replaced on the first tick that has a viewport.
* **FOV and aspect ratio.** The actor copies `GetFOVAngle()` as is. If the player view adjusts its FOV through an aspect ratio constraint, the reflection may not line up with the surface.
  <!-- TODO: verify the alignment on viewports whose aspect ratio differs from the camera's; this depends on engine projection settings outside the module -->
* **Controller is not checked for locality.** On a dedicated server, the first controller belongs to a remote player, and the actor still runs its camera math for it.
* **Cost.** The actor does not change `bCaptureEveryFrame` and does no visibility or distance culling. A mirror that is off screen or far away still captures.
* **Removed from gameplay.** `RemoveFromGameplay()` hides the actor and disables collision, but does not stop its tick or the scene capture.
* **Replication.** The base class marks the actor replicated and always relevant. The module replicates no mirror data; each machine computes its own reflection.
* **One render target per mirror.** Mirrors that share a target overwrite each other. A Blueprint default that references a render target asset is shared by every instance.
* **Clip plane support.** The engine applies a scene capture clip plane only when the project enables the global clip plane (`r.AllowGlobalClipPlane`).
* **Geometry near the surface.** With a negative offset, anything within that distance behind the surface is not clipped, including the back faces of a thick mirror mesh. The actor does not hide `MirrorMesh` from its own capture.
* **Viewer behind the mirror.** There is no side check. The reflection is computed for either side.
* **Negative scale.** It flips the mesh but not the direction the mirror math treats as the front, which follows the component rotation only.
* **Camera timing.** The class does not change its tick group. With engine defaults, actors tick before the camera manager updates, so the reflection can trail the camera by one frame.
  <!-- TODO: verify that ALimenGameplayActor does not change the tick group; its source is in LimenCore, outside this module -->
* **No editor preview of the reflection math.** The class does not tick in editor viewports, so the capture follows the viewer only during play.

## Related

* [Quick Start: Scene Capture Mirror](limen-mirrors-quickstart-scene-capture-mirror.md)
* [Module Overview](limen-mirrors-overview.md)
* [`ALimenSceneCaptureMirror` API Reference](limen-mirrors-api-alimen-scene-capture-mirror.md)
