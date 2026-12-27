# ALimenSceneCaptureMirror

 | |
 :--- | :--- |
 **Module** | `LimenMirrors` |
 **Header** | `#include "Actors/LimenSceneCaptureMirror.h"` |
 **Inherits** | `ALimenGameplayActor` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenSceneCaptureMirror` is an actor that positions a 2D scene capture as the reflection of the first player camera relative to a mirror mesh. Its capture, pivot, and mesh are separate components: the pivot defines the clipping plane and capture attachment point, while the mesh transform supplies the mirror coordinate space used by the reflection calculation.

The actor provides this component hierarchy and per-frame capture positioning, but the constructor does not assign a static mesh, material, or render target. Configure those assets on the actor or a subclass. At `BeginPlay`, it binds the capture target to the configured texture parameter only when material slot 0 already contains a `UMaterialInstanceDynamic`; it does not create a dynamic material instance. The class has no delegates or Blueprint-callable functions.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
`SceneCapture` | `TObjectPtr<USceneCaptureComponent2D>` | Default subobject named `SceneCapture`; clip-plane use enabled | `EditDefaultsOnly, BlueprintReadOnly` | Captures the reflected view. It is attached to `SceneCapturePivot`; this constructor does not assign its `TextureTarget`. |
`SceneCapturePivot` | `TObjectPtr<USceneComponent>` | Default subobject named `SceneCapturePivot` | `EditDefaultsOnly, BlueprintReadOnly` | Attached to `MirrorMesh`; its location and forward vector determine the capture clip plane. |
`MirrorMesh` | `TObjectPtr<UStaticMeshComponent>` | Default subobject named `MirrorMesh` | `EditDefaultsOnly, BlueprintReadOnly` | Attached to the root and used as the mirror surface and reflection transform. No static mesh or material is assigned by the constructor. |
`RenderTargetMaterialParameterName` | `FName` | `"Texture"` | `EditDefaultsOnly, BlueprintReadOnly` | Name of the texture parameter set on a dynamic material instance found in `MirrorMesh` material slot 0 during `BeginPlay`. |
`ClipPlaneOffset` | `float` | `-3.f` | `EditAnywhere, BlueprintReadOnly` | Multiplied by the pivot's forward vector and added to its world location to set the capture clip-plane base while clip-plane rendering is enabled. |
`LocalPlayerController` | `TWeakObjectPtr<APlayerController>` | Invalid until resolved during `Tick` | Private; C++ only | Weakly caches the world's first player controller. If the weak pointer becomes invalid, `Tick` attempts to retrieve the first player controller again. |
`CachedViewportSize` | `FVector2D` | No explicit initializer | Private; C++ only | Assigned the positive viewport size when a render target is resized. The current implementation does not read this cache to avoid subsequent resize calls. |
`CachedFOV` | `float` | No explicit initializer | Private; C++ only | Stores the camera FOV last copied to the scene capture; `Tick` compares the current FOV against this value before updating it. |

## Functions

### `ALimenSceneCaptureMirror`

```cpp
ALimenSceneCaptureMirror();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Creates a root scene component, attaches the mirror mesh to it, attaches the capture pivot to the mesh, and attaches the scene capture to the pivot. It enables the scene capture clip plane, sets `RenderTargetMaterialParameterName` to `"Texture"`, and sets `ClipPlaneOffset` to `-3.f`. It does not configure a mesh, material, or render target.

### `BeginPlay`

```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls `Super::BeginPlay()`, then gets material slot 0 from `MirrorMesh`. If the material casts to `UMaterialInstanceDynamic`, it sets the configured texture parameter to `SceneCapture->TextureTarget` (including a null target if none was assigned). If the material is null or not dynamic, no binding is performed; no dynamic instance is created.

### `Tick`

```cpp
virtual void Tick(float DeltaTime) override;
```
* **Specifiers:** C++ only
* **Parameters:** `DeltaTime` — Passed to the superclass tick; this override does not otherwise use it.
* **Returns:** Nothing.
* **Behavior:** Calls `Super::Tick(DeltaTime)`. If `GEngine` and its game viewport exist, it reads the viewport dimensions. When `SceneCapture` has a render target and both dimensions are positive, it stores the dimensions in `CachedViewportSize`, rounds them to integer pixels, and calls `ResizeTarget`. This happens each tick with a usable viewport; the cached size is not checked to suppress repeated calls. When clip-plane use is enabled, it sets the clip-plane base to the pivot's world location plus its forward vector multiplied by `ClipPlaneOffset`, and sets the clip-plane normal to that forward vector.

  The actor lazily caches the world's first player controller in a weak pointer. When that controller and its camera manager are valid, the capture FOV is updated only when the camera FOV differs from `CachedFOV`. It converts the camera location and rotation into the mirror mesh's local space using a copy of the mesh transform with scale set to one. The local X location is negated; the relative rotation is clamped, its yaw is increased by 180 degrees and then negated, and its roll is negated. The adjusted location and rotation are transformed back through the scale-free mirror transform and applied to `SceneCapture` with `SetWorldLocationAndRotation`. If no valid controller or camera manager is available, only this camera-driven FOV and transform update is skipped; the viewport and enabled clip-plane updates still run.

## Lifecycle & Usage Notes

The constructor creates and attaches the components before play begins. `BeginPlay` attempts the material-parameter binding once; therefore, assign a render target and provide a dynamic material instance in slot 0 before play if the actor is expected to display the capture. The constructor does not create either asset or material instance. `Tick` reads the global game viewport dimensions and the world's first player controller, not an arbitrary viewer or an explicitly selected local player. Render-target resizing requires a target and positive viewport dimensions and is requested every such tick. Without a usable viewport the target keeps its previous size; without a valid camera manager the camera-driven capture transform and FOV are left unchanged. There is no explicit teardown override; the controller reference is weak and components follow normal actor ownership.

`SceneCapture`, `SceneCapturePivot`, and `MirrorMesh` are exposed as read-only Blueprint properties, while asset/configuration setup is expected in defaults or a subclass. The viewport-size cache is currently written but not used to detect changes. The type is not marked with a `LIMENMIRRORS_API` export macro, so its availability to C++ in another module may be restricted in modular builds; see the [module overview](limen-mirrors-overview.md).

## Related
* [Scene Capture Mirror System](limen-mirrors-system-scene-capture-mirror.md)
* [Quick Start](limen-mirrors-quickstart-scene-capture-mirror.md)
* [Module Overview](limen-mirrors-overview.md)