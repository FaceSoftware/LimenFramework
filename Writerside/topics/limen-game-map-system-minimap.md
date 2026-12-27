# Minimap

 | |
 :--- | :--- |
 **Module** | `LimenGameMap` |
 **Entry Point** | `ULimenMinimapComponent` |
 **Dependencies** | Public: `Core`, `CoreUObject`, `Engine`. Private: `Slate`, `SlateCore`, `RenderCore`, `RHI`. |

## Overview & Problem Solved

A live minimap needs a capture camera that follows the player, a texture to render into, and a material that UI can display. `ULimenMinimapComponent` wires these together when its owner initializes and releases them when the owner is torn down.

<warning>
<p>The component is marked as work in progress in its header: it may be broken or partially implemented.</p>
</warning>

Use it when the map should show the actual level geometry around an actor, updated at runtime, without authoring map textures. It renders the scene a second time, so for a static level a pre-drawn map image is much cheaper.

The component only produces the image. Widgets, markers, zoom controls, and fog of war are up to you.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenMinimapComponent`](limen-game-map-api-ulimen-minimap-component.md) | `UActorComponent` added to the actor the map follows. Creates, configures, and destroys the capture and the material instance. |
 `USceneCaptureComponent2D` | Top-down orthographic camera attached to the owner's root component. Returned by `GetSceneCapture()`. |
 `UTextureRenderTarget2D` (`MiniMapRenderTarget`) | Receives the captured image. You supply it. |
 `UMaterialInterface` (`RenderTargetMaterial`) | Soft reference to the display material. You supply it. |
 `UMaterialInstanceDynamic` | Instance of the display material with the render target bound to it. Returned by `GetMiniMapMaterial()`. |

[`FLimenGameMapModule`](limen-game-map-api-flimen-game-map-module.md) is the module entry point. It takes no part in the minimap: its startup and shutdown functions are empty.

The data flows in one direction:

```text
Owner root component
  -> scene capture (orthographic, looking down, base color)
     -> MiniMapRenderTarget
        -> dynamic material (texture parameter "Texture")
           -> your UI
```

The component does not reference any UI class or other Limen module. The material instance is the boundary between capture and presentation.

### Configuration

 Member | Default | Effect |
 :--- | :--- | :--- |
 `MiniMapRenderTarget` | `nullptr` | Assigned to the capture's `TextureTarget`. Without it there is no image. |
 `RenderTargetMaterial` | Empty | Loaded synchronously and instantiated. If empty, `GetMiniMapMaterial()` returns `nullptr`. |
 `MaterialParameter` | `Texture` | Name of the texture parameter that receives the render target. |
 `MiniMapRootOffset` | `(0, 0, 500)` | Relative location of the capture under the owner's root. `Z` also sets the clip plane height. |

All four are `protected` and `EditDefaultsOnly`. Set them in the defaults of a Blueprint component template, or in a C++ or Blueprint subclass. They are not editable on placed instances, and there are no setters.

The capture component is held in a private `UPROPERTY()` with no edit specifier, so these defaults do not expose its settings. Change values such as `OrthoWidth` through `GetSceneCapture()`.

## Lifecycle & Data Flow

### Construction

The constructor:

1. Sets `PrimaryComponentTick.bCanEverTick` and `bWantsInitializeComponent` to `true`.
2. Sets the `MaterialParameter` and `MiniMapRootOffset` defaults.
3. Creates the capture as a default subobject named `SceneCaptureComponent`.

`GetSceneCapture()` therefore returns a non-null, unconfigured capture before initialization.

### Initialization

`InitializeComponent()` does all of the setup:

1. Logs a work-in-progress notice with the component's path to `LogLimenMinimap` at `Display` verbosity.
2. Creates a new capture if the previous one was released.
3. If there is an owner, caches the half-height of its bounds from **colliding components only**, excluding child actors. An owner without collision gives `0`.
4. If the owner has a root component, attaches the capture to it with `KeepRelativeTransform` and sets the capture's relative location to `MiniMapRootOffset`.
5. Overwrites these capture settings:

    Capture setting | Value |
    :--- | :--- |
    Relative rotation | Straight down (pitch -90) |
    `ProjectionType` | `Orthographic` |
    `CaptureSource` | `SCS_BaseColor` |
    `TextureTarget` | `MiniMapRenderTarget` |
    `ClipPlaneNormal` | `(0, 0, -1)` |
    `bEnableClipPlane` | `true` |
    `ClipPlaneBase` | See [Clip Plane](#clip-plane). |

6. Registers the capture if there is an owner and a world and it is not registered yet.
7. Discards any previous material instance, loads `RenderTargetMaterial` with `LoadSynchronous()`, creates an instance named `MiniMapMaterial`, and sets `MaterialParameter` to the render target.

`OrthoWidth`, `bCaptureEveryFrame`, and `bCaptureOnMovement` are not changed, so the engine defaults apply.

### Clip Plane

The clip plane is a horizontal world-space plane. Its base is:

```text
ClipPlaneBase = OwnerActorLocation + (0, 0, MiniMapRootOffset.Z - OwnerHalfHeight)
```

The normal points down, so the plane is meant to cut away geometry above it, such as ceilings, and keep what is below. With the default offset, the plane is `500 - OwnerHalfHeight` units above the actor location.

The plane only takes effect if the project's global clip plane setting (`r.AllowGlobalClipPlane`) is enabled. The component does not check the setting.

<!-- TODO: verify which side of a scene capture clip plane the engine keeps; this is engine behavior and is not established by the module code. -->

### Runtime

The capture follows the owner because it is attached to the root component. Rendering is driven by the scene capture's own settings.

`TickComponent()` calls `Super` and then recomputes `ClipPlaneBase` from the owner's current location, so the clip plane moves with the owner. It does not update the capture's transform or settings, and it reuses the half-height cached at initialization. `BeginPlay()` only calls `Super`.

Because the rotation is relative to the root, the map turns with the owner: the top of the image is the owner's forward direction. Pitch and roll of the root also tilt the capture.

### Teardown

`UninitializeComponent()` calls `Super`, releases the material instance, destroys the capture, and clears the reference to it. Both getters then return `nullptr`. The render target is not cleared, so it keeps the last captured image.

A later `InitializeComponent()` builds a new capture and material instance. Settings you applied to the old capture are lost, and widgets still holding the old material must fetch the new one.

### Object Lifetime

The component holds the render target, the capture, and the material instance in `UPROPERTY` `TObjectPtr` members, so they are tracked by garbage collection. The capture and material instance references do not keep the component itself alive. An automation test checks that a component that was never initialized can be collected.

## Decoupling & Extension Points

 Hook | Kind | Use |
 :--- | :--- | :--- |
 `InitializeComponent()` | C++ `virtual` | Prepare the render target before `Super`, and adjust the capture after it. |
 `UninitializeComponent()` | C++ `virtual` | Release your own resources. Call `Super`. |
 `BeginPlay()` | C++ `virtual` | Empty apart from `Super`. |
 `TickComponent()` | C++ `virtual` | Add per-frame logic such as zoom. Call `Super` to keep the clip plane following the owner. |
 `GetSceneCapture()` | `BlueprintCallable` | Change zoom (`OrthoWidth`), capture rate, rotation, position, or hidden actors. |
 `GetMiniMapMaterial()` | `BlueprintCallable` | Display the map, or set further parameters on the material. |

The component declares no delegates, interfaces, or Gameplay Tags.

## Limitations & Edge Cases

- **Camera and clip plane are coupled.** `MiniMapRootOffset.Z` sets both the camera height and the clip height. To separate them, move the capture after initialization; the clip plane still follows `MiniMapRootOffset`.
- **The clip plane ignores the root's rotation and scale.** The capture offset is relative to the root, while the clip height is a plain world-space Z offset. On a scaled, pitched, or rolled root the two no longer line up.
- **Cached half-height.** Changes to the owner's bounds after initialization, such as crouching, do not change the cached value.
- **Tick order.** The clip plane is updated during the component's own tick, with no tick prerequisite on the owner's movement. If the owner moves later in the frame, the plane lags by one frame. Disabling component tick freezes it.
- **No root component.** The capture is not attached and `MiniMapRootOffset` is not applied to it.
- **Initialization-time configuration.** Changing the render target, material, or parameter name later does not reconfigure anything. A new `MiniMapRootOffset` only affects the clip plane, on the next tick.
- **Silent failure.** A missing render target, material, or texture parameter produces no log message.
- **Capture cost.** With the engine's default capture flags, the capture renders the scene again every frame. The component has no setting to throttle it.
- **Every instance captures.** There is no local-control or net-mode check. If the component is a default subobject of a character class, remote and AI characters create captures too.
- **Shared render target.** Instances that use the same render target asset overwrite each other's image.
- **Owner is visible.** No actors or components are hidden from the capture, so the owner's own meshes can appear in the map.
- **Unlit image.** `SCS_BaseColor` shows material base color without lighting or shadows. It reads from the deferred renderer's buffers.
- **Blocking load.** The display material is loaded synchronously on the game thread during initialization.
- **No replication.** The component is purely local presentation and has no replicated state.

<!-- TODO: verify SCS_BaseColor output with forward shading and mobile renderers. -->

## Related

* [Quick Start: Minimap](limen-game-map-quickstart-minimap.md)
* [Module Overview](limen-game-map-overview.md)
