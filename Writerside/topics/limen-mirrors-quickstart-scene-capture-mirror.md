# Scene Capture Mirror

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenMirrors"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`. The example below also needs `Engine`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenMirrors" });
  ```
- **Required Setup:**
  - **Global clip plane.** Enable **Project Settings > Engine > Rendering > Support global clip plane for Planar Reflections**, then restart the editor. This adds to `DefaultEngine.ini`:
    ```ini
    [/Script/Engine.RendererSettings]
    r.AllowGlobalClipPlane=True
    ```
  - **Mirror mesh.** A flat static mesh that faces its local **+X** axis, with its pivot on the reflective face. You can scale it with positive values. The engine `Plane` mesh faces +Z, and rotating the component does not fix this, because the mirror plane follows the component's axes.
  - **Mirror material.** An unlit material with a texture parameter named `Texture`, connected to **Emissive Color**. Sample it with **ScreenPosition > ViewportUV**, with the horizontal coordinate flipped (`U' = 1 - U`).

<!-- TODO: verify the material setup against the project's mirror material; no material is part of the module source. The UV mapping is derived from the capture transform, FOV matching, and viewport-sized render target. -->

No Gameplay Tags, data assets, or developer settings are required.

## Minimal C++ Integration

This example is a spawner actor in your game module. It creates a mirror at its own location, so point the spawner's +X axis out of the wall.

### 1. Include the Required Headers

The mirror's header is `Actors/LimenSceneCaptureMirror.h`. The class is not exported, so naming the C++ type from your module fails to link in editor builds. The example loads the class by path and uses `AActor`, so it does not include that header.

`MyMirrorSpawner.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyMirrorSpawner.generated.h"

class UMaterialInterface;
class UStaticMesh;

UCLASS()
class AMyMirrorSpawner : public AActor
{
	GENERATED_BODY()

public:
	AMyMirrorSpawner();

protected:
	virtual void BeginPlay() override;

	/** Flat mesh facing +X. */
	UPROPERTY(EditAnywhere, Category = "Mirror")
	TObjectPtr<UStaticMesh> MirrorSurface;

	/** Material with a "Texture" parameter. */
	UPROPERTY(EditAnywhere, Category = "Mirror")
	TObjectPtr<UMaterialInterface> MirrorMaterial;
};
```

### 2. Core Usage

`MyMirrorSpawner.cpp`:

```cpp
#include "MyMirrorSpawner.h"

#include "Components/SceneCaptureComponent2D.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

AMyMirrorSpawner::AMyMirrorSpawner()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AMyMirrorSpawner::BeginPlay()
{
	Super::BeginPlay();

	// A dedicated server has no viewport and needs no reflection.
	if (!GEngine || !GEngine->GameViewport || !MirrorSurface || !MirrorMaterial)
	{
		return;
	}

	UClass* MirrorClass = LoadClass<AActor>(nullptr, TEXT("/Script/LimenMirrors.LimenSceneCaptureMirror"));
	if (!MirrorClass)
	{
		return;
	}

	// The spawner's scale sizes the mirror; it does not affect the reflection math.
	const FTransform SpawnTransform = GetActorTransform();

	// Deferred, so the components are configured before the mirror's BeginPlay.
	AActor* Mirror = GetWorld()->SpawnActorDeferred<AActor>(MirrorClass, SpawnTransform, this);
	if (!Mirror)
	{
		return;
	}

	// Each machine spawns and configures its own mirror.
	Mirror->SetReplicates(false);

	UStaticMeshComponent* Surface = Cast<UStaticMeshComponent>(
		Mirror->GetDefaultSubobjectByName(TEXT("MirrorMesh")));
	USceneCaptureComponent2D* Capture = Cast<USceneCaptureComponent2D>(
		Mirror->GetDefaultSubobjectByName(TEXT("SceneCapture")));

	if (Surface && Capture)
	{
		Surface->SetStaticMesh(MirrorSurface);
		// BeginPlay binds the render target only to a dynamic instance on slot 0.
		Surface->CreateDynamicMaterialInstance(0, MirrorMaterial);

		// One target per mirror. The initial size is a placeholder:
		// the mirror resizes the target to the viewport when it ticks.
		UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(Mirror);
		Target->InitAutoFormat(256, 256);
		Capture->TextureTarget = Target;

		// Keeps the mirror surface out of its own reflection.
		Capture->HideComponent(Surface);
	}

	Mirror->FinishSpawning(SpawnTransform);
}
```

### Blueprint alternative

1. Create a Blueprint with **LimenSceneCaptureMirror** as its parent class.
2. Assign the mesh to `MirrorMesh`.
3. In **Event BeginPlay** or the Construction Script, create a dynamic material instance on `MirrorMesh` element 0.
4. In the same place, create a render target and assign it to `SceneCapture` **Texture Target**. Any initial size works, because the mirror resizes it to the viewport. A render target asset also works for a single mirror, but every instance that uses it shares it.
5. Place the Blueprint in the level with its +X axis pointing out of the wall.

## Verification

1. Play the level and stand in front of the mirror, on its +X side.
2. The surface shows the room in front of it. Move and turn: the reflection follows the camera, and an object on your left appears on the left side of the mirror.
3. Run `Limen.Mirrors.Capture.HeadlessAndCameraLifecycle` from the Session Frontend **Automation** tab. It checks the actor's clip plane, FOV, and capture location (including a scaled mirror), not your mesh or material.

The module writes no log messages, so a setup mistake shows only on screen.

## Common Pitfalls

* **Mirror shows the material's default texture.** Slot 0 was not a `UMaterialInstanceDynamic` at `BeginPlay`, the parameter name does not match, or the render target was assigned too late.
* **Reflection is offset or slides as you move.** The mesh pivot is not on the reflective face.
* **Reflection is rotated or wrong from every angle.** The mesh does not face its local +X axis.
* **Reflection is horizontally reversed.** The material does not flip `U`.
* **Mirror shows the wall behind it.** The global clip plane is disabled in the project.
* **Parts of the room are cut off, or objects behind the mirror appear.** `SceneCapturePivot` was moved or rotated. It defines the clip plane, so keep its relative transform at identity.
* **Mirror is black or filled by one surface.** Something within 3 units behind the surface blocks the capture. Hide it from the capture or change `ClipPlaneOffset`.
* **Render target resolution is ignored.** The mirror resizes any assigned target, including a render target asset, to the game viewport. There is no resolution scale.
* **Two mirrors show the same image.** They share a render target.
* **Hidden mirror still costs frame time.** Removing it from gameplay does not stop the capture. Also set `bCaptureEveryFrame` to `false` on `SceneCapture`, and restore it when you add the mirror back.

## Next Steps
* [Architecture: Scene Capture Mirror](limen-mirrors-system-scene-capture-mirror.md)
* [`ALimenSceneCaptureMirror` API Reference](limen-mirrors-api-alimen-scene-capture-mirror.md)
* [Module Overview](limen-mirrors-overview.md)
