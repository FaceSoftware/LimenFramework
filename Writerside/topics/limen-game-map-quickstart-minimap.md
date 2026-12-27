# Minimap

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenGameMap"` to your `.Build.cs`. `UMG` is only needed for the widget in this example:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine",
      "UMG", "LimenGameMap"
  });
  ```
- **Required Setup:**
  - A display material, by default with a texture parameter named `Texture`. For UMG, set **Material Domain** to **User Interface** and connect the parameter's RGB to **Final Color**. The example assumes it is saved as `/Game/UI/M_Minimap`.
  - The global clip plane, for the component's clip plane to take effect. Enable **Project Settings > Rendering > Support global clip plane for Planar Reflections**, or add this to `DefaultEngine.ini`, then restart the editor:
    ```ini
    [/Script/Engine.RendererSettings]
    r.AllowGlobalClipPlane=True
    ```

No Gameplay Tags are required.

<warning>
<p><code>ULimenMinimapComponent</code> is marked as work in progress in its header: it may be broken or partially implemented.</p>
</warning>

## Minimal C++ Integration

This example adds a minimap to the locally controlled character and shows it in a widget. The component subclass supplies a render target, a material, a camera height, and a zoom level. The base class attaches and registers the capture itself.

### 1. Subclass the Component

```cpp
// MyMinimapComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/LimenMinimapComponent.h"
#include "MyMinimapComponent.generated.h"

UCLASS()
class MYGAME_API UMyMinimapComponent : public ULimenMinimapComponent
{
	GENERATED_BODY()

public:
	UMyMinimapComponent();

	virtual void InitializeComponent() override;
};
```

```cpp
// MyMinimapComponent.cpp
#include "MyMinimapComponent.h"

#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"

UMyMinimapComponent::UMyMinimapComponent()
{
	// Replace with the path of your display material.
	RenderTargetMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/UI/M_Minimap.M_Minimap")));

	// Camera height above the root. The clip plane sits this value minus the owner's
	// half-height above the actor location, so lower it to cut away low ceilings.
	MiniMapRootOffset = FVector(0.f, 0.f, 300.f);
}

void UMyMinimapComponent::InitializeComponent()
{
	// The base class reads the render target during initialization, so create it first.
	if (!MiniMapRenderTarget)
	{
		MiniMapRenderTarget = NewObject<UTextureRenderTarget2D>(this);
		MiniMapRenderTarget->InitAutoFormat(512, 512);
	}

	Super::InitializeComponent();

	USceneCaptureComponent2D* Capture = GetSceneCapture();
	Capture->OrthoWidth = 2048.f;

	// Optional: keep the map north-up instead of turning with the owner.
	Capture->SetUsingAbsoluteRotation(true);
	Capture->SetWorldRotation(FRotator(-90.f, 0.f, 0.f));

	// Optional: keep the owner's own meshes out of the map.
	Capture->HideActorComponents(GetOwner());
}
```

Remove the two rotation lines for a heading-up map.

### 2. Add It to the Local Character

```cpp
// MyCharacter.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyCharacter.generated.h"

class UMyMinimapComponent;

UCLASS()
class MYGAME_API AMyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	virtual void PawnClientRestart() override;

	UMyMinimapComponent* GetMinimap() const { return Minimap; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UMyMinimapComponent> Minimap;
};
```

```cpp
// MyCharacter.cpp
#include "MyCharacter.h"

#include "MyMinimapComponent.h"

void AMyCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	// Runs for the locally controlled pawn only, so remote and AI characters get no capture.
	if (!Minimap)
	{
		Minimap = NewObject<UMyMinimapComponent>(this);
		Minimap->RegisterComponent(); // Initializes the component on an initialized actor.
	}
}
```

### 3. Display the Map

```cpp
// MyMinimapWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MyMinimapWidget.generated.h"

class UImage;

UCLASS(Abstract)
class MYGAME_API UMyMinimapWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> MapImage;
};
```

```cpp
// MyMinimapWidget.cpp
#include "MyMinimapWidget.h"

#include "Components/Image.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MyCharacter.h"
#include "MyMinimapComponent.h"

void UMyMinimapWidget::NativeConstruct()
{
	Super::NativeConstruct();

	const AMyCharacter* Character = Cast<AMyCharacter>(GetOwningPlayerPawn());
	const UMyMinimapComponent* Minimap = Character ? Character->GetMinimap() : nullptr;

	if (UMaterialInstanceDynamic* Material = Minimap ? Minimap->GetMiniMapMaterial() : nullptr)
	{
		MapImage->SetBrushFromMaterial(Material);
	}
}
```

Create a Widget Blueprint from `MyMinimapWidget` with an Image named `MapImage`, and add it to the viewport after the character has been possessed.

### Blueprint-Only Alternative

Create a Blueprint child of `ULimenMinimapComponent` and, in **Class Defaults**, set `MiniMapRenderTarget` to a render target asset and assign `RenderTargetMaterial`. Set `MiniMapRootOffset` for the camera height. After adding it to the owner, use **Get Scene Capture** on `BeginPlay` to set the zoom, and **Get Mini Map Material** to feed your Image widget.

<!-- TODO: verify that the editor allows a Blueprint child; the UCLASS does not declare Blueprintable itself. -->

## Verification

1. Play in editor. The image shows the level around the character from above, unlit, and scrolls as you move.
2. `GetSceneCapture()->IsRegistered()` returns `true` and its `TextureTarget` is not null.
3. `GetMiniMapMaterial()` returns a material instance.
4. The Output Log shows the `LogLimenMinimap` work-in-progress notice when the component initializes.
5. Run the automation tests filtered on `Limen.GameMap`. `LimenIntegration.Rendered.Minimap.Output` additionally checks rendered pixels and needs a real RHI.

## Common Pitfalls

- **Black or static image.** Check that a render target is assigned before `InitializeComponent()`. A missing target is not logged.
- **Setting the render target too late.** Assigning `MiniMapRenderTarget` after initialization changes neither the capture nor the material.
- **Null material.** `RenderTargetMaterial` is empty by default, and `GetMiniMapMaterial()` is `nullptr` before initialization and after uninitialization.
- **Wrong parameter name.** If your material parameter is not called `Texture`, set `MaterialParameter` to its name.
- **Ceilings still visible.** Check that `r.AllowGlobalClipPlane` is enabled and that the clip plane, at `MiniMapRootOffset.Z` minus the owner's half-height above the actor, is below the ceiling.
- **Missing geometry.** Anything above the clip plane is meant to be cut away. Raise `MiniMapRootOffset.Z` if tall geometry should appear.
- **Settings applied too early.** Location, rotation, projection, capture source, texture target, and clip plane values are overwritten by `InitializeComponent()`. Change them afterwards.
- **Owner without a root component.** The capture is not attached and `MiniMapRootOffset` is not applied to it.
- **Component on every character.** As a default subobject it also captures for remote and AI characters, all writing to a shared render target asset if one is assigned.
- **Performance.** The scene is captured every frame by default. To throttle it, set `bCaptureEveryFrame` and `bCaptureOnMovement` to `false` and call `CaptureScene()` from your own timer.
- **Missed `Super`.** Skipping `Super::UninitializeComponent()` leaves the capture alive. Skipping `Super::TickComponent()` stops the clip plane from following the owner.

## Next Steps

* [Architecture: Minimap](limen-game-map-system-minimap.md)
* [`ULimenMinimapComponent` API Reference](limen-game-map-api-ulimen-minimap-component.md)
* [Module Overview](limen-game-map-overview.md)
