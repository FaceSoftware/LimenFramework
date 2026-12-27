# ULimenMinimapComponent

 | |
 :--- | :--- |
 **Module** | `LimenGameMap` |
 **Header** | `#include "Components/LimenMinimapComponent.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenMinimapComponent` captures a top-down view around its owning actor into a texture render target and exposes a dynamic material that uses that texture. It creates and configures a `USceneCaptureComponent2D`, attaches it to the owner's root component when one is available, and positions the capture using a configurable root offset.

The component supplies the capture and material, not a minimap widget, map markers, fog of war, or world-map data. A consumer is responsible for displaying `GetMiniMapMaterial()` in its own UI. The class is explicitly marked work in progress in its header and logs that warning on each initialization. Its clip plane requires the project's global clip plane setting, `r.AllowGlobalClipPlane`.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `MiniMapRenderTarget` | `TObjectPtr<UTextureRenderTarget2D>` | Unassigned (`nullptr` until configured) | `EditDefaultsOnly, Category = "Minimap"` | Render target assigned to the scene capture. Set this to the texture that should receive the captured base-color image. |
 `RenderTargetMaterial` | `TSoftObjectPtr<UMaterialInterface>` | Unassigned | `EditDefaultsOnly, Category = "Minimap"` | Soft reference to the material used to display the render target. Initialization synchronously loads it; if it cannot be loaded, no dynamic material is created. |
 `MaterialParameter` | `FName` | `"Texture"` | `EditDefaultsOnly, Category = "Minimap"` | Texture parameter name set on the dynamic material to the scene capture's target. The configured material must expose a compatible texture parameter. |
 `MiniMapRootOffset` | `FVector` | `(0, 0, 500)` | `EditDefaultsOnly, Category = "Minimap"` | Relative capture offset from the owner's root. Its Z value is also used to compute the clip-plane base. |

## Functions

### `ULimenMinimapComponent`
```cpp
ULimenMinimapComponent();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Enables component ticking, requests component initialization, sets `MaterialParameter` to `"Texture"` and `MiniMapRootOffset` to `(0, 0, 500)`, and creates the `USceneCaptureComponent2D` default subobject named `SceneCaptureComponent`.

### `InitializeComponent`
```cpp
virtual void InitializeComponent() override;
```
* **Specifiers:** C++ override of `UActorComponent::InitializeComponent`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass, logs the work-in-progress notice, and creates a capture component with `NewObject` if the existing capture pointer is invalid. It resets the cached owner half-height, then—if there is an owner—gets its actor bounds and caches the Z extent. If the owner has a root component, the capture is attached while keeping relative transform and moved to `MiniMapRootOffset`. The capture is then pointed down, set to orthographic projection and `SCS_BaseColor`, assigned `MiniMapRenderTarget`, and configured with a downward clip-plane normal and clipping enabled. It updates the clip-plane base and registers the capture if both owner and world exist and the capture is not already registered. Finally it clears any previous dynamic material, synchronously loads `RenderTargetMaterial`, creates a dynamic instance owned by this component, and, if creation succeeds, assigns the capture target to `MaterialParameter`.

### `UninitializeComponent`
```cpp
virtual void UninitializeComponent() override;
```
* **Specifiers:** C++ override of `UActorComponent::UninitializeComponent`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass, releases the dynamic material reference, destroys the capture component if valid, then clears its pointer. A later initialization can recreate the capture component.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override of `UActorComponent::BeginPlay`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass. It performs no additional minimap setup; capture and material configuration happen in `InitializeComponent`.

### `TickComponent`
```cpp
virtual void TickComponent(float DeltaTime, enum ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction) override;
```
* **Specifiers:** C++ override of `UActorComponent::TickComponent`
* **Parameters:** `DeltaTime`, `TickType`, and `ThisTickFunction` are passed to the superclass; this implementation does not otherwise use them.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass, then updates the scene capture's clip-plane base from the owner's current actor location and the cached owner half-height. It does not recompute the owner's bounds each tick.

### `GetMiniMapMaterial`
```cpp
UMaterialInstanceDynamic* GetMiniMapMaterial() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Minimap")`
* **Parameters:** None.
* **Returns:** The dynamic material created during initialization, or `nullptr` if initialization has not created one or the configured material could not be loaded or instanced.
* **Behavior:** Returns the stored `RenderTargetMaterialInstance` pointer without changing state.

### `GetSceneCapture`
```cpp
USceneCaptureComponent2D* GetSceneCapture() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Minimap")`
* **Parameters:** None.
* **Returns:** The component producing the minimap capture, or `nullptr` after teardown or if it is unavailable.
* **Behavior:** Returns the stored `SceneCaptureComponent` pointer without changing state.

## Lifecycle & Usage Notes

Add the component to an actor or Blueprint and configure its render target and display material before initialization. The dynamic material is created at initialization, so query the getters after initialization when consuming the resources. The material parameter name must match a texture parameter in the configured material; the render target must also be set for the capture to write to the intended texture. The referenced material is loaded synchronously during initialization.

```cpp
#include "Components/LimenMinimapComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Materials/MaterialInstanceDynamic.h"

void UseMinimap(ULimenMinimapComponent* Minimap)
{
    if (!IsValid(Minimap))
    {
        return;
    }

    UMaterialInstanceDynamic* DisplayMaterial = Minimap->GetMiniMapMaterial();
    USceneCaptureComponent2D* Capture = Minimap->GetSceneCapture();
    if (DisplayMaterial && Capture)
    {
        // Supply DisplayMaterial to the UI that presents the minimap.
    }
}
```

The capture is attached and positioned only if the owner has a root component. Its half-height is cached once during initialization, while each tick updates the clip-plane base using the owner's current location; changing actor bounds later does not refresh that cached height. `UpdateClipPlaneBase` is private and only changes the base when both the owner and capture are valid. Teardown destroys the capture and clears the dynamic material. The component has no delegates or replication behavior in its implementation.

Runtime state consists of the transient `RenderTargetMaterialInstance`, the `SceneCaptureComponent` UObject reference, and `OwnerHalfHeight`, initialized to zero during component initialization and then set from the owner's bounds when an owner exists.

## Related
* [Minimap System](limen-game-map-system-minimap.md)
* [Minimap Quick Start](limen-game-map-quickstart-minimap.md)
* [Module Overview](limen-game-map-overview.md)