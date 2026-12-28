// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenGameplayActor.h"
#include "LimenSceneCaptureMirror.generated.h"


class UMaterialInstanceDynamic;
class UTextureRenderTarget2D;
class UTextureRenderTarget;
class USceneCaptureComponent2D;

/** @brief Mirror actor that renders a scene capture onto its mesh. */
UCLASS()
class ALimenSceneCaptureMirror : public ALimenGameplayActor
{
	GENERATED_BODY()

public:
	/** @brief Creates the capture, pivot, and mirror mesh components. */
	ALimenSceneCaptureMirror();
	/** @brief Initializes the local player view used to position the mirror capture. */
	virtual void BeginPlay() override;
	/** @brief Updates the capture transform and clipping plane for the local view. */
	virtual void Tick(float DeltaTime) override;

protected:
	/** @brief Scene capture that supplies the mirror render target. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<USceneCaptureComponent2D> SceneCapture;
	/** @brief Pivot used to orient the capture relative to the viewer. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<USceneComponent> SceneCapturePivot;
	/** @brief Visible mesh displaying the captured scene. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent> MirrorMesh;

	/** @brief Material parameter receiving the scene capture render target. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FName RenderTargetMaterialParameterName;
	/** @brief Offset applied to the capture clipping plane. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float ClipPlaneOffset;

private:
	friend struct FLimenMirrorTestAccess;
	/** Cached local player controller used to read the viewer camera. */
	TWeakObjectPtr<APlayerController> LocalPlayerController;
	/** Last viewport dimensions applied to the render target. */
	FVector2D CachedViewportSize;
	/** Last camera field of view applied to the scene capture. */
	float CachedFOV;
	
};
